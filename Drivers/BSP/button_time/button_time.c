#include "button_time.h"

/** @brief 按钮 2 信号所在端口，与引脚及 GPIO 时钟使能宏配套配置。 */
#define BUTTON_TIME_GPIO_PORT GPIOA
/** @brief 按钮 2 接 PA1，对应 TIM2 默认映射的 CH2，按下时与 GND 接通。 */
#define BUTTON_TIME_GPIO_PIN GPIO_PIN_1
/** @brief 使能按钮 2 所在 GPIOA 端口时钟。 */
#define BUTTON_TIME_GPIO_CLK_ENABLE() __HAL_RCC_GPIOA_CLK_ENABLE()
/** @brief 按钮信号使用 GPIO 输入模式，定时器从该引脚采集边沿。 */
#define BUTTON_TIME_GPIO_MODE GPIO_MODE_INPUT
/** @brief 内部上拉使按钮松开时保持高电平。 */
#define BUTTON_TIME_GPIO_PULL GPIO_PULLUP
/** @brief 按钮按下时输入为低电平，需要与上下拉和捕获极性成组修改。 */
#define BUTTON_TIME_PRESSED_LEVEL GPIO_PIN_RESET
/** @brief 按下边沿为下降沿，与低电平有效的按钮接线对应。 */
#define BUTTON_TIME_PRESS_POLARITY TIM_INPUTCHANNELPOLARITY_FALLING
/** @brief 松开边沿为上升沿，与上拉输入对应。 */
#define BUTTON_TIME_RELEASE_POLARITY TIM_INPUTCHANNELPOLARITY_RISING
/** @brief 使能 AFIO 时钟，以选择 TIM2 默认引脚映射。 */
#define BUTTON_TIME_AFIO_CLK_ENABLE() __HAL_RCC_AFIO_CLK_ENABLE()
/** @brief 关闭 TIM2 重映射，使通道 2 使用 PA1。 */
#define BUTTON_TIME_AFIO_REMAP() __HAL_AFIO_REMAP_TIM2_DISABLE()
/** @brief 输入捕获使用 TIM2，其计数器及分频配置由本驱动独占。 */
#define BUTTON_TIME_TIMER_INSTANCE TIM2
/** @brief 使能 TIM2 外设时钟，与定时器实例对应。 */
#define BUTTON_TIME_TIMER_CLK_ENABLE() __HAL_RCC_TIM2_CLK_ENABLE()
/** @brief 使用通道 2，将 PA1 的 TI2 输入直接映射到 CCR2。 */
#define BUTTON_TIME_TIMER_CHANNEL TIM_CHANNEL_2
/** @brief HAL 回调中用于识别通道 2 的活动通道标识。 */
#define BUTTON_TIME_ACTIVE_CHANNEL HAL_TIM_ACTIVE_CHANNEL_2
/** @brief TIM2 全局中断号，与启动向量表中的 TIM2_IRQHandler 对应。 */
#define BUTTON_TIME_IRQN TIM2_IRQn
/** @brief TIM2 抢占优先级为 2，使捕获和溢出处理优先于 USART1。 */
#define BUTTON_TIME_IRQ_PRIORITY 2U
/**
 * @brief APB1 定时器输入时钟，单位为 Hz，随系统时钟配置更新。
 * @note APB1 不分频时等于 PCLK1，存在分频时等于 PCLK1 的两倍。
 */
#define BUTTON_TIME_TIMER_CLOCK_HZ \
    (HAL_RCC_GetPCLK1Freq() * (((RCC->CFGR & RCC_CFGR_PPRE1) == 0U) ? 1U : 2U))
/** @brief 目标计数频率为 1 MHz，每个计数对应 1 微秒。 */
#define BUTTON_TIME_COUNTER_HZ 1000000U
/** @brief 16 位计数器从 0 计到 65535，每 65536 微秒溢出一次。 */
#define BUTTON_TIME_TIMER_PERIOD 65535U
/**
 * @brief 输入滤波编码为 3，即以定时器采样时钟连续采样 8 次确认电平。
 * @note 当前 CKD 为 DIV1，72 MHz 下滤波窗口约 0.11 微秒，机械消抖另行处理。
 */
#define BUTTON_TIME_INPUT_FILTER 3U
/** @brief 按下和松开均要求电平稳定 20000 微秒，即 20 ms。 */
#define BUTTON_TIME_DEBOUNCE_US 20000U

typedef enum
{
    BUTTON_WAIT_IDLE,
    BUTTON_WAIT_PRESS,
    BUTTON_WAIT_RELEASE
} button_phase_t;

static TIM_HandleTypeDef button_timer;
static volatile uint64_t timer_base_us;
static volatile uint64_t edge_time_us;
static volatile bool edge_pending;
static button_phase_t phase;
static uint64_t press_time_us;

/* 调用方已屏蔽中断。UIF 已置位时重新读取 CNT，使其与下一周期匹配。 */
static uint64_t counter_time_us(void)
{
    uint64_t base = timer_base_us;
    uint32_t counter = __HAL_TIM_GET_COUNTER(&button_timer);

    if (__HAL_TIM_GET_FLAG(&button_timer, TIM_FLAG_UPDATE) != RESET)
    {
        base += BUTTON_TIME_TIMER_PERIOD + 1U;
        counter = __HAL_TIM_GET_COUNTER(&button_timer);
    }

    return base + counter;
}

/* 调用方已屏蔽中断。消抖期间保持同一极性，重复边沿刷新候选时间戳。 */
static void arm_capture(uint32_t polarity)
{
    CLEAR_BIT(button_timer.Instance->CCER, TIM_CCER_CC2E);
    __HAL_TIM_SET_CAPTUREPOLARITY(&button_timer, BUTTON_TIME_TIMER_CHANNEL, polarity);
    __HAL_TIM_CLEAR_FLAG(&button_timer, TIM_FLAG_CC2 | TIM_FLAG_CC2OF);
    edge_pending = false;
    SET_BIT(button_timer.Instance->CCER, TIM_CCER_CC2E);
}

HAL_StatusTypeDef button_time_init(void)
{
    GPIO_InitTypeDef gpio = {0};
    TIM_IC_InitTypeDef capture = {0};
    uint32_t timer_clock = BUTTON_TIME_TIMER_CLOCK_HZ;

    if ((timer_clock < BUTTON_TIME_COUNTER_HZ) ||
        ((timer_clock % BUTTON_TIME_COUNTER_HZ) != 0U) ||
        ((timer_clock / BUTTON_TIME_COUNTER_HZ) > 65536U))
    {
        return HAL_ERROR;
    }

    BUTTON_TIME_GPIO_CLK_ENABLE();
    BUTTON_TIME_AFIO_CLK_ENABLE();
    BUTTON_TIME_AFIO_REMAP();
    BUTTON_TIME_TIMER_CLK_ENABLE();

    gpio.Pin = BUTTON_TIME_GPIO_PIN;
    gpio.Mode = BUTTON_TIME_GPIO_MODE;
    gpio.Pull = BUTTON_TIME_GPIO_PULL;
    HAL_GPIO_Init(BUTTON_TIME_GPIO_PORT, &gpio);

    button_timer.Instance = BUTTON_TIME_TIMER_INSTANCE;
    button_timer.Init.Prescaler = timer_clock / BUTTON_TIME_COUNTER_HZ - 1U;
    button_timer.Init.CounterMode = TIM_COUNTERMODE_UP;
    button_timer.Init.Period = BUTTON_TIME_TIMER_PERIOD;
    button_timer.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    button_timer.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_IC_Init(&button_timer) != HAL_OK)
    {
        return HAL_ERROR;
    }

    capture.ICPolarity = BUTTON_TIME_RELEASE_POLARITY;
    capture.ICSelection = TIM_ICSELECTION_DIRECTTI;
    capture.ICPrescaler = TIM_ICPSC_DIV1;
    capture.ICFilter = BUTTON_TIME_INPUT_FILTER;
    if (HAL_TIM_IC_ConfigChannel(&button_timer, &capture,
                                BUTTON_TIME_TIMER_CHANNEL) != HAL_OK)
    {
        return HAL_ERROR;
    }

    phase = BUTTON_WAIT_IDLE;
    timer_base_us = 0U;
    edge_time_us = 0U;
    press_time_us = 0U;
    edge_pending = HAL_GPIO_ReadPin(BUTTON_TIME_GPIO_PORT, BUTTON_TIME_GPIO_PIN) !=
                   BUTTON_TIME_PRESSED_LEVEL;

    /* HAL 初始化的 UG 会置 UIF，启动前清除，避免凭空增加一个溢出周期。 */
    __HAL_TIM_SET_COUNTER(&button_timer, 0U);
    __HAL_TIM_CLEAR_FLAG(&button_timer, TIM_FLAG_UPDATE | TIM_FLAG_CC2 | TIM_FLAG_CC2OF);
    HAL_NVIC_ClearPendingIRQ(BUTTON_TIME_IRQN);
    HAL_NVIC_SetPriority(BUTTON_TIME_IRQN, BUTTON_TIME_IRQ_PRIORITY, 0U);
    __HAL_TIM_ENABLE_IT(&button_timer, TIM_IT_UPDATE);
    if (HAL_TIM_IC_Start_IT(&button_timer, BUTTON_TIME_TIMER_CHANNEL) != HAL_OK)
    {
        __HAL_TIM_DISABLE_IT(&button_timer, TIM_IT_UPDATE);
        return HAL_ERROR;
    }
    HAL_NVIC_EnableIRQ(BUTTON_TIME_IRQN);
    return HAL_OK;
}

bool button_time_read(uint64_t *duration_us)
{
    uint32_t interrupt_mask = __get_PRIMASK();
    bool complete = false;
    bool pressed;
    uint64_t captured_time;

    if (duration_us == NULL)
    {
        return false;
    }

    /* 64 位时间戳和状态作为一个整体读取，临界区内完成极性切换。 */
    __disable_irq();
    pressed = HAL_GPIO_ReadPin(BUTTON_TIME_GPIO_PORT, BUTTON_TIME_GPIO_PIN) ==
              BUTTON_TIME_PRESSED_LEVEL;
    if (!edge_pending ||
        (__HAL_TIM_GET_FLAG(&button_timer, TIM_FLAG_CC2) != RESET) ||
        (pressed != (phase == BUTTON_WAIT_PRESS)) ||
        ((counter_time_us() - edge_time_us) < BUTTON_TIME_DEBOUNCE_US))
    {
        __set_PRIMASK(interrupt_mask);
        return false;
    }

    /* 停止捕获后再次核查，避免清掉临界区内刚到达的重复边沿。 */
    CLEAR_BIT(button_timer.Instance->CCER, TIM_CCER_CC2E);
    if ((__HAL_TIM_GET_FLAG(&button_timer, TIM_FLAG_CC2) != RESET) ||
        ((HAL_GPIO_ReadPin(BUTTON_TIME_GPIO_PORT, BUTTON_TIME_GPIO_PIN) ==
          BUTTON_TIME_PRESSED_LEVEL) != pressed))
    {
        SET_BIT(button_timer.Instance->CCER, TIM_CCER_CC2E);
        __set_PRIMASK(interrupt_mask);
        return false;
    }

    captured_time = edge_time_us;
    switch (phase)
    {
        case BUTTON_WAIT_IDLE:
            phase = BUTTON_WAIT_PRESS;
            arm_capture(BUTTON_TIME_PRESS_POLARITY);
            break;

        case BUTTON_WAIT_PRESS:
            press_time_us = captured_time;
            phase = BUTTON_WAIT_RELEASE;
            arm_capture(BUTTON_TIME_RELEASE_POLARITY);
            break;

        case BUTTON_WAIT_RELEASE:
            *duration_us = captured_time - press_time_us;
            complete = true;
            phase = BUTTON_WAIT_PRESS;
            arm_capture(BUTTON_TIME_PRESS_POLARITY);
            break;
    }

    /* 若电平在切换极性时已变化且未被捕获，等待稳定松开后重新同步。 */
    if (((HAL_GPIO_ReadPin(BUTTON_TIME_GPIO_PORT, BUTTON_TIME_GPIO_PIN) ==
          BUTTON_TIME_PRESSED_LEVEL) != pressed) &&
        (__HAL_TIM_GET_FLAG(&button_timer, TIM_FLAG_CC2) == RESET))
    {
        phase = BUTTON_WAIT_IDLE;
        arm_capture(BUTTON_TIME_RELEASE_POLARITY);
        edge_time_us = counter_time_us();
        edge_pending = HAL_GPIO_ReadPin(BUTTON_TIME_GPIO_PORT, BUTTON_TIME_GPIO_PIN) !=
                       BUTTON_TIME_PRESSED_LEVEL;
    }

    __set_PRIMASK(interrupt_mask);
    return complete;
}

void button_time_irq_handler(void)
{
    HAL_TIM_IRQHandler(&button_timer);
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *timer)
{
    uint32_t captured;
    uint64_t base;

    if ((timer->Instance != BUTTON_TIME_TIMER_INSTANCE) ||
        (timer->Channel != BUTTON_TIME_ACTIVE_CHANNEL))
    {
        return;
    }

    captured = HAL_TIM_ReadCapturedValue(timer, BUTTON_TIME_TIMER_CHANNEL);
    base = timer_base_us;
    /* HAL 先处理捕获再处理更新。低半区捕获且 UIF 挂起，属于下一周期。 */
    if ((__HAL_TIM_GET_FLAG(timer, TIM_FLAG_UPDATE) != RESET) &&
        (captured < ((BUTTON_TIME_TIMER_PERIOD + 1U) / 2U)))
    {
        base += BUTTON_TIME_TIMER_PERIOD + 1U;
    }

    edge_time_us = base + captured;
    edge_pending = true;
    /* 重复同极性边沿时采用最后一次捕获，重新开始 20 ms 稳定确认。 */
    __HAL_TIM_CLEAR_FLAG(timer, TIM_FLAG_CC2OF);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *timer)
{
    if (timer->Instance == BUTTON_TIME_TIMER_INSTANCE)
    {
        timer_base_us += BUTTON_TIME_TIMER_PERIOD + 1U;
    }
}

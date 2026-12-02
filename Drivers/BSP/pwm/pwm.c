#include "pwm.h"
#include "stm32f1xx_hal.h"

/* TIM4_CH3 的有效映射为 PB8；换线时需同步选择芯片支持的定时器通道映射。 */
/**
 * @brief PWM 输出 GPIO 端口。
 * @note 必须与定时器通道的复用映射匹配。
 */
#define PWM_GPIO_PORT GPIOB
/**
 * @brief PWM 输出端口引脚。
 * @note 必须与所选定时器实例和通道支持的引脚映射匹配。
 */
#define PWM_GPIO_PIN GPIO_PIN_8
/**
 * @brief 使能 PWM 输出引脚所在 GPIO 端口时钟。
 * @note 该时钟宏必须与 PWM_GPIO_PORT 使用同一端口。
 */
#define PWM_GPIO_CLK_ENABLE() __HAL_RCC_GPIOB_CLK_ENABLE()
/**
 * @brief PWM 引脚的 GPIO 工作模式，定时器输出使用复用推挽。
 */
#define PWM_GPIO_MODE GPIO_MODE_AF_PP
/**
 * @brief PWM 引脚的内部上拉或下拉配置。
 */
#define PWM_GPIO_PULL GPIO_NOPULL
/**
 * @brief PWM 引脚的 GPIO 输出速度配置。
 */
#define PWM_GPIO_SPEED GPIO_SPEED_FREQ_HIGH
/**
 * @brief 使能 AFIO 时钟，以配置定时器引脚重映射。
 */
#define PWM_AFIO_CLK_ENABLE() __HAL_RCC_AFIO_CLK_ENABLE()
/**
 * @brief 选择 TIM4 引脚映射，当前关闭重映射以使用默认 PB8。
 * @note 换线时应按芯片复用表选择对应重映射。
 */
#define PWM_AFIO_REMAP() __HAL_AFIO_REMAP_TIM4_DISABLE()
/**
 * @brief 生成 PWM 波形的定时器实例。
 * @note 必须支持所选通道及 GPIO 引脚映射。
 */
#define PWM_TIMER_INSTANCE TIM4
/**
 * @brief 使能 PWM 定时器时钟。
 * @note 该时钟宏必须与 PWM_TIMER_INSTANCE 对应。
 */
#define PWM_TIMER_CLK_ENABLE() __HAL_RCC_TIM4_CLK_ENABLE()
/**
 * @brief 生成 PWM 波形的定时器通道。
 * @note 必须与定时器实例、AFIO 配置和 GPIO 引脚成组匹配。
 */
#define PWM_TIMER_CHANNEL TIM_CHANNEL_3
/**
 * @brief PWM 输出极性，当前为低电平有效以点亮 LED1。
 */
#define PWM_OUTPUT_POLARITY TIM_OCPOLARITY_LOW
/**
 * @brief 定时器预分频寄存器值，当前值为 71。
 * @note 实际分频系数为该值加一，即 72。
 */
#define PWM_TIMER_PRESCALER 71U
/**
 * @brief 定时器自动重装载值，当前值为 999。
 * @note PWM 频率为计数频率除以该值加一，当前为 1 kHz。
 */
#define PWM_TIMER_PERIOD 999U

static TIM_HandleTypeDef pwm_timer;

void pwm_init(void)
{
    GPIO_InitTypeDef gpio = {0};
    TIM_OC_InitTypeDef channel = {0};

    PWM_GPIO_CLK_ENABLE();
    PWM_AFIO_CLK_ENABLE();
    PWM_AFIO_REMAP();
    PWM_TIMER_CLK_ENABLE();

    gpio.Pin = PWM_GPIO_PIN;
    gpio.Mode = PWM_GPIO_MODE;
    gpio.Pull = PWM_GPIO_PULL;
    gpio.Speed = PWM_GPIO_SPEED;
    HAL_GPIO_Init(PWM_GPIO_PORT, &gpio);

    pwm_timer.Instance = PWM_TIMER_INSTANCE;
    /* 72 MHz 定时器时钟经 72 分频后为 1 MHz，PWM 频率为 1 kHz。 */
    pwm_timer.Init.Prescaler = PWM_TIMER_PRESCALER;
    pwm_timer.Init.CounterMode = TIM_COUNTERMODE_UP;
    pwm_timer.Init.Period = PWM_TIMER_PERIOD;
    pwm_timer.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    pwm_timer.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_PWM_Init(&pwm_timer) != HAL_OK)
    {
        while (1)
        {
        }
    }

    channel.OCMode = TIM_OCMODE_PWM1;
    channel.Pulse = 0U;
    /* LED1 为低电平点亮，因此反转输出极性。 */
    channel.OCPolarity = PWM_OUTPUT_POLARITY;
    channel.OCFastMode = TIM_OCFAST_DISABLE;
    if (HAL_TIM_PWM_ConfigChannel(&pwm_timer, &channel, PWM_TIMER_CHANNEL) != HAL_OK)
    {
        while (1)
        {
        }
    }

    if (HAL_TIM_PWM_Start(&pwm_timer, PWM_TIMER_CHANNEL) != HAL_OK)
    {
        while (1)
        {
        }
    }
}

void pwm_set_duty(uint16_t duty)
{
    if (duty > PWM_DUTY_MAX)
    {
        duty = PWM_DUTY_MAX;
    }

    __HAL_TIM_SET_COMPARE(&pwm_timer, PWM_TIMER_CHANNEL, duty);
}

#include "pwm.h"
#include "stm32f1xx_hal.h"

#define PWM_TIMER_PRESCALER 71U
#define PWM_TIMER_PERIOD 999U

static TIM_HandleTypeDef pwm_timer;

void pwm_init(void)
{
    GPIO_InitTypeDef gpio = {0};
    TIM_OC_InitTypeDef channel = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_TIM4_CLK_ENABLE();

    gpio.Pin = GPIO_PIN_8;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &gpio);

    pwm_timer.Instance = TIM4;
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
    channel.OCPolarity = TIM_OCPOLARITY_LOW;
    channel.OCFastMode = TIM_OCFAST_DISABLE;
    if (HAL_TIM_PWM_ConfigChannel(&pwm_timer, &channel, TIM_CHANNEL_3) != HAL_OK)
    {
        while (1)
        {
        }
    }

    if (HAL_TIM_PWM_Start(&pwm_timer, TIM_CHANNEL_3) != HAL_OK)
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

    __HAL_TIM_SET_COMPARE(&pwm_timer, TIM_CHANNEL_3, duty);
}

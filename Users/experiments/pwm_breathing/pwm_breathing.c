#include "experiments/experiments.h"
#include "delay.h"
#include "pwm.h"

/**
 * @brief 逐步调节 TIM4_CH3 的 PWM 占空比，使 LED1 循环渐亮、渐暗。
 *
 * TIM4 每 1 µs 计数一次，从 0 数到 999 后重新开始，一个 PWM 周期为 1 ms。
 * pwm_set_duty(duty) 将 duty 写入比较寄存器 CCR3。在当前低电平有效的配置下，
 * 计数值小于 CCR3 时 PB8 输出低电平，LED1 亮，其余时间输出高电平，LED1 灭。
 * 例如 duty 为 250 时，每周期亮 250 µs、灭 750 µs。duty 越大，每周期点亮
 * 的时间越长，人眼看到的 LED 就越亮。
 */
void experiment_pwm_breathing(void)
{
    pwm_init();

    uint16_t duty = 0U;
    int16_t direction = 5;

    while (1)
    {
        /* 延时期间，TIM4 以当前占空比自动输出约 10 个 PWM 周期。 */
        pwm_set_duty(duty);
        delay_ms(10);

        /* 每步增减 5‰，在全亮和全灭时换向。单程 200 步约 2 秒，一次呼吸约 4 秒。 */
        if (direction > 0)
        {
            if (duty >= PWM_DUTY_MAX - (uint16_t)direction)
            {
                duty = PWM_DUTY_MAX;
                direction = -direction;
            }
            else
            {
                duty += (uint16_t)direction;
            }
        }
        else
        {
            if (duty <= (uint16_t)(-direction))
            {
                duty = 0U;
                direction = -direction;
            }
            else
            {
                duty -= (uint16_t)(-direction);
            }
        }
    }
}

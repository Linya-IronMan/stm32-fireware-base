#include "experiments/experiments.h"
#include "delay.h"
#include "pwm.h"

/**
 * @brief 用两个 for 循环逐步增减 TIM4 的 CCR3，使 LED1 渐亮、渐暗。
 *
 * pwm_set_duty() 将 duty 写入 CCR3。每个 1 ms 的 PWM 周期内，
 * 计数值小于 CCR3 时 PB8 输出低电平，LED1 点亮。
 * duty 每增加 5，LED1 在每个周期内就多亮 5 µs。
 */
void experiment_pwm_breathing_for(void)
{
    const int duty_step = 10;
    const uint16_t step_delay_ms = 10U;

    pwm_init();

    while (1)
    {
        /* 从全灭开始渐亮，每档保持 10 ms，200 档约需 2 秒。 */
        for (int duty = 0; duty < (int)PWM_DUTY_MAX; duty += duty_step)
        {
            pwm_set_duty((uint16_t)duty);
            /* 等待期间，TIM4 以当前占空比持续输出约 10 个 PWM 周期。
             * 每隔 10 ms 才调高一档亮度，让人眼能看到逐渐变亮的过程。 */
            delay_ms(step_delay_ms);
        }

        /* 从全亮开始渐暗，下一轮由第一个循环写入 0。 */
        for (int duty = PWM_DUTY_MAX; duty > 0; duty -= duty_step)
        {
            pwm_set_duty((uint16_t)duty);
            delay_ms(step_delay_ms);
        }
    }
}

#ifndef EXPERIMENTS_H
#define EXPERIMENTS_H

/** 使用 PWM 使 LED1 循环渐亮、渐暗。 */
void experiment_pwm_breathing(void);

/** 用两个 for 循环分别控制 LED1 渐亮和渐暗。 */
void experiment_pwm_breathing_for(void);

/** 每隔约一秒通过 USART1 打印一次计数。 */
void experiment_uart_print(void);

#endif

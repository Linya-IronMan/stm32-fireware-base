#ifndef EXPERIMENTS_H
#define EXPERIMENTS_H

/** 使用 PWM 使 LED1 循环渐亮、渐暗。 */
void experiment_pwm_breathing(void);

/** 用两个 for 循环分别控制 LED1 渐亮和渐暗。 */
void experiment_pwm_breathing_for(void);

/** 每隔约一秒通过 USART1 打印一次计数。 */
void experiment_uart_print(void);

/** 使用通道 2 输入捕获统计按钮 2 按下的持续时间，并通过 USART1 输出。 */
void experiment_button_time(void);

#endif

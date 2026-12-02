#ifndef __PWM_H__
#define __PWM_H__

#include <stdint.h>

#define PWM_DUTY_MAX 1000U  /* 占空比单位为千分比。 */

void pwm_init(void);
void pwm_set_duty(uint16_t duty);

#endif

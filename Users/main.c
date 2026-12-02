#include "sys.h"
#include "delay.h"
#include "pwm.h"

int main(void)
{
    HAL_Init();
    stm32_clock_init(RCC_PLL_MUL9);
    pwm_init();

    uint16_t duty = 0U;
    int16_t direction = 5;

    while (1)
    {
        pwm_set_duty(duty);
        delay_ms(10);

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

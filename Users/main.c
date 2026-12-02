#include "sys.h"
#include "delay.h"
#include "led.h"


int main(void)
{
    HAL_Init();                         /* 初始化HAL库 */
    stm32_clock_init(RCC_PLL_MUL9);     /* 设置时钟, 72Mhz */
    led_init();                         /* 初始化LED灯 */
//    led1_on();                        /* 点亮LED1 */
//    led1_off();                       /* 熄灭LED1 */

    while(1)
    {
//        led1_toggle();
        led1_on();
        delay_ms(2000);
        led1_off();
        delay_ms(2000);
    }
}

#include "experiments/experiments.h"
#include "delay.h"
#include "uart1.h"
#include <stdio.h>

/** 通过 USART1 打印递增的计数，方便在终端确认程序持续运行。 */
void experiment_uart_print(void)
{
    unsigned long count = 0;

    uart1_init(115200U);
    while (1)
    {
        printf("Hello world ! USART1 count=%lu\r\n", count);
        ++count;
        delay_ms(1000U);
    }
}

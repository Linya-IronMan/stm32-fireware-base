#include "experiments/experiments.h"
#include "button_time.h"
#include "uart1.h"
#include <stdio.h>

void experiment_button_time(void)
{
    uint64_t duration_us;
    unsigned long count = 0U;

    uart1_init(115200U);
    if (button_time_init() != HAL_OK)
    {
        printf("Button2 timer initialization failed\r\n");
        while (1)
        {
            HAL_Delay(1000U);
        }
    }

    printf("Button2: PA1 / TIM2_CH2, active low, debounce 20 ms\r\n");
    printf("Release Button2, then press and hold to measure\r\n");
    while (1)
    {
        if (button_time_read(&duration_us))
        {
            ++count;
            printf("Button2 #%lu held %lu.%06lu s\r\n", count,
                   (unsigned long)(duration_us / 1000000U),
                   (unsigned long)(duration_us % 1000000U));
        }
        HAL_Delay(1U);
    }
}

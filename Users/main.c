#include "sys.h"
#include "experiments/experiments.h"

int main(void)
{
    HAL_Init();
    stm32_clock_init(RCC_PLL_MUL9);
    experiment_pwm_breathing_for();
}

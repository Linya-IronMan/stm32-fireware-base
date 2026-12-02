#include "sys.h"

/* 板载时钟输入及总线分频配置。HSE_VALUE 在 HAL 配置头文件中定义。 */
/**
 * @brief 系统时钟使用的振荡器类型，当前选择外部高速时钟 HSE。
 */
#define SYS_CLOCK_OSCILLATOR_TYPE RCC_OSCILLATORTYPE_HSE
/**
 * @brief HSE 振荡器启用状态。
 * @note 外部时钟频率由 HAL 配置中的 HSE_VALUE 指定。
 */
#define SYS_CLOCK_HSE_STATE RCC_HSE_ON
/**
 * @brief HSE 输入到 PLL 前的预分频系数。
 */
#define SYS_CLOCK_HSE_PREDIVIDER RCC_HSE_PREDIV_DIV1
/**
 * @brief PLL 输入时钟源。
 * @note 须与振荡器配置及 PLL 倍频参数匹配。
 */
#define SYS_CLOCK_PLL_SOURCE RCC_PLLSOURCE_HSE
/**
 * @brief SYSCLK 到 HCLK 的 AHB 分频系数。
 */
#define SYS_CLOCK_AHB_DIVIDER RCC_SYSCLK_DIV1
/**
 * @brief HCLK 到 APB1 的分频系数。
 * @note 该值影响 APB1 外设和定时器时钟。
 */
#define SYS_CLOCK_APB1_DIVIDER RCC_HCLK_DIV2
/**
 * @brief HCLK 到 APB2 的分频系数，影响 APB2 外设时钟。
 */
#define SYS_CLOCK_APB2_DIVIDER RCC_HCLK_DIV1


/**
 * @brief       系统时钟初始化函数
 * @param       plln: PLL倍频系数(PLL倍频), 取值范围: 2~16
 */
void stm32_clock_init(uint32_t plln)
{
    HAL_StatusTypeDef ret = HAL_ERROR;
    RCC_OscInitTypeDef rcc_osc_init = {0};
    RCC_ClkInitTypeDef rcc_clk_init = {0};

    rcc_osc_init.OscillatorType = SYS_CLOCK_OSCILLATOR_TYPE;       /* 选择要配置HSE */
    rcc_osc_init.HSEState = SYS_CLOCK_HSE_STATE;                         /* 打开HSE */
    rcc_osc_init.HSEPredivValue = SYS_CLOCK_HSE_PREDIVIDER;          /* HSE预分频系数 */
    rcc_osc_init.PLL.PLLState = RCC_PLL_ON;                     /* 打开PLL */
    rcc_osc_init.PLL.PLLSource = SYS_CLOCK_PLL_SOURCE;             /* PLL时钟源选择HSE */
    rcc_osc_init.PLL.PLLMUL = plln;                             /* PLL倍频系数 */
    ret = HAL_RCC_OscConfig(&rcc_osc_init);                     /* 初始化 */

    if (ret != HAL_OK)
    {
        while (1);                                              /* 时钟初始化失败，之后的程序将可能无法正常执行，可以在这里加入自己的处理 */
    }

    /* 选中PLL作为系统时钟源并且配置HCLK,PCLK1和PCLK2*/
    rcc_clk_init.ClockType = (RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2);
    rcc_clk_init.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;        /* 设置系统时钟来自PLL */
    rcc_clk_init.AHBCLKDivider = SYS_CLOCK_AHB_DIVIDER;               /* AHB分频系数为1 */
    rcc_clk_init.APB1CLKDivider = SYS_CLOCK_APB1_DIVIDER;                /* APB1分频系数为2 */
    rcc_clk_init.APB2CLKDivider = SYS_CLOCK_APB2_DIVIDER;                /* APB2分频系数为1 */
    ret = HAL_RCC_ClockConfig(&rcc_clk_init, FLASH_LATENCY_2);  /* 同时设置FLASH延时周期为2WS，也就是3个CPU周期。 */

    if (ret != HAL_OK)
    {
        while (1);                                              /* 时钟初始化失败，之后的程序将可能无法正常执行，可以在这里加入自己的处理 */
    }
}



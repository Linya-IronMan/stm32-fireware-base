#include "delay.h"

/* 延时使用当前 HCLK 驱动 SysTick，时钟切换后由 CMSIS 更新 SystemCoreClock。 */
/**
 * @brief SysTick 输入时钟频率，单位为 Hz。
 * @note 取自 CMSIS 的 SystemCoreClock，并随 HCLK 更新。
 */
#define DELAY_SYSTICK_CLOCK_HZ SystemCoreClock


/**
  * @brief  微秒级延时
  * @param  nus 延时时长，范围：0~233015
  */
void delay_us(uint32_t nus)
{
    uint32_t temp;
    SysTick->LOAD = (DELAY_SYSTICK_CLOCK_HZ / 1000000U) * nus;                           /* 设置定时器重装值 */
    SysTick->VAL = 0x00;                                /* 清空当前计数值 */
    SysTick->CTRL |= 1 << 2;                            /* 设置分频系数为1分频 */
    SysTick->CTRL |= 1 << 0;                            /* 启动定时器 */
    do
    {
        temp = SysTick->CTRL;
    } while ((temp & 0x01) && !(temp & (1 << 16)));     /* 等待计数到0 */
    SysTick->CTRL &= ~(1 << 0);                         /* 关闭定时器 */
}

/**
  * @brief  毫秒级延时
  * @param  nms 延时时长，范围：0~4294967295
  */
void delay_ms(uint32_t nms)
{
    while(nms--)
        delay_us(1000);
}
 
/**
  * @brief  秒级延时
  * @param  ns 延时时长，范围：0~4294967295
  */
void delay_s(uint32_t ns)
{
    while(ns--)
        delay_ms(1000);
}

/**
  * @brief  重写HAL_Delay函数
  * @param  nms 延时时长，范围：0~4294967295
  */
void HAL_Delay(uint32_t nms)
{
    delay_ms(nms);
}

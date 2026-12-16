#ifndef BUTTON_TIME_H
#define BUTTON_TIME_H

#include "stm32f1xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

/**
 * @brief 初始化按钮 2 的 TIM2_CH2 输入捕获，在系统时钟配置完成后调用一次。
 * @return HAL_OK 表示计时已启动，其他值表示初始化失败。
 */
HAL_StatusTypeDef button_time_init(void);

/**
 * @brief 执行非阻塞消抖，并读取一次完整按下、松开操作的持续时间。
 * @param duration_us 接收持续时间，单位为微秒，必须提供有效指针。
 * @return true 表示取得一次新结果，false 表示继续等待。
 * @note 在主循环中每隔约 1 ms 调用，结果使用消抖确认前的硬件捕获时间戳。
 *       上电时已按住的按钮会在松开后重新等待下一次操作。
 */
bool button_time_read(uint64_t *duration_us);

/** @brief TIM2 中断入口调用此函数，处理通道 2 捕获与计数器溢出。 */
void button_time_irq_handler(void);

#endif

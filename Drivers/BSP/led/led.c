#include "led.h"
#include "sys.h"

/**
 * @brief LED1 所连接的 GPIO 端口。
 */
#define LED1_GPIO_PORT GPIOB
/**
 * @brief LED1 所连接的端口引脚。
 */
#define LED1_GPIO_PIN GPIO_PIN_8
/**
 * @brief 使能 LED1 所在 GPIO 端口时钟。
 * @note 该时钟宏必须与 LED1_GPIO_PORT 使用同一端口。
 */
#define LED1_GPIO_CLK_ENABLE() __HAL_RCC_GPIOB_CLK_ENABLE()
/**
 * @brief 点亮 LED1 时 GPIO 输出的电平。
 * @note 当前电路为低电平有效。
 */
#define LED1_ON_LEVEL GPIO_PIN_RESET
/**
 * @brief 熄灭 LED1 时 GPIO 输出的电平。
 * @note 应与 LED1_ON_LEVEL 相反。
 */
#define LED1_OFF_LEVEL GPIO_PIN_SET
/**
 * @brief LED1 GPIO 的工作模式，当前为推挽输出。
 */
#define LED1_GPIO_MODE GPIO_MODE_OUTPUT_PP
/**
 * @brief LED1 GPIO 的内部上拉或下拉配置。
 */
#define LED1_GPIO_PULL GPIO_PULLUP
/**
 * @brief LED1 GPIO 输出速度配置。
 */
#define LED1_GPIO_SPEED GPIO_SPEED_FREQ_HIGH


//初始化GPIO函数
void led_init(void)
{
    GPIO_InitTypeDef gpio_initstruct;
    //打开时钟
    LED1_GPIO_CLK_ENABLE();                           // 使能GPIOB时钟
    
    //调用GPIO初始化函数
    gpio_initstruct.Pin = LED1_GPIO_PIN;                       // LED1对应的引脚
    gpio_initstruct.Mode = LED1_GPIO_MODE;             // 推挽输出
    gpio_initstruct.Pull = LED1_GPIO_PULL;                     // 上拉
    gpio_initstruct.Speed = LED1_GPIO_SPEED;           // 高速
    HAL_GPIO_Init(LED1_GPIO_PORT, &gpio_initstruct);
    //关闭LED
    led1_off();
}

//点亮LED1的函数
void led1_on(void)
{
    HAL_GPIO_WritePin(LED1_GPIO_PORT, LED1_GPIO_PIN, LED1_ON_LEVEL);   // 拉低LED1引脚，点亮LED1
}

//熄灭LED1的函数
void led1_off(void)
{
    HAL_GPIO_WritePin(LED1_GPIO_PORT, LED1_GPIO_PIN, LED1_OFF_LEVEL);     // 拉高LED1引脚，熄灭LED1
}

//翻转LED1状态的函数
void led1_toggle(void)
{
    HAL_GPIO_TogglePin(LED1_GPIO_PORT, LED1_GPIO_PIN);
}

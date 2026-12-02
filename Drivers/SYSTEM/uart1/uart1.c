#include "sys.h"
#include "uart1.h"
#include "string.h"

/* USART1 默认映射为 PA9(TX)/PA10(RX)，可按芯片 AFIO 复用表修改。 */
/**
 * @brief UART 外设实例，当前为 USART1。
 * @note 更换实例时还需同步修改 IRQ 处理函数和启动向量表。
 */
#define UART1_INSTANCE USART1
/**
 * @brief 使能 UART 外设时钟。
 * @note 该时钟宏必须与 UART1_INSTANCE 对应。
 */
#define UART1_PERIPHERAL_CLK_ENABLE() __HAL_RCC_USART1_CLK_ENABLE()
/**
 * @brief UART TX 信号连接的 GPIO 端口。
 */
#define UART1_TX_GPIO_PORT GPIOA
/**
 * @brief UART TX 信号连接的端口引脚。
 * @note 须与 USART1 当前 AFIO 映射匹配。
 */
#define UART1_TX_GPIO_PIN GPIO_PIN_9
/**
 * @brief 使能 TX 引脚所在 GPIO 端口时钟。
 * @note 该时钟宏必须与 UART1_TX_GPIO_PORT 对应。
 */
#define UART1_TX_GPIO_CLK_ENABLE() __HAL_RCC_GPIOA_CLK_ENABLE()
/**
 * @brief TX 引脚工作模式，UART 发送使用复用推挽输出。
 */
#define UART1_TX_GPIO_MODE GPIO_MODE_AF_PP
/**
 * @brief TX 引脚的内部上拉或下拉配置。
 */
#define UART1_TX_GPIO_PULL GPIO_PULLUP
/**
 * @brief TX 引脚的 GPIO 输出速度配置。
 */
#define UART1_TX_GPIO_SPEED GPIO_SPEED_FREQ_HIGH
/**
 * @brief UART RX 信号连接的 GPIO 端口。
 */
#define UART1_RX_GPIO_PORT GPIOA
/**
 * @brief UART RX 信号连接的端口引脚。
 * @note 须与 USART1 当前 AFIO 映射匹配。
 */
#define UART1_RX_GPIO_PIN GPIO_PIN_10
/**
 * @brief 使能 RX 引脚所在 GPIO 端口时钟。
 * @note 该时钟宏必须与 UART1_RX_GPIO_PORT 对应。
 */
#define UART1_RX_GPIO_CLK_ENABLE() __HAL_RCC_GPIOA_CLK_ENABLE()
/**
 * @brief RX 引脚工作模式，UART 接收使用复用输入。
 */
#define UART1_RX_GPIO_MODE GPIO_MODE_AF_INPUT
/**
 * @brief RX 引脚的内部上拉或下拉配置。
 */
#define UART1_RX_GPIO_PULL GPIO_PULLUP
/**
 * @brief RX 引脚的 GPIO 速度配置。
 */
#define UART1_RX_GPIO_SPEED GPIO_SPEED_FREQ_HIGH
/**
 * @brief 使能 AFIO 时钟，以配置 USART1 引脚重映射。
 */
#define UART1_AFIO_CLK_ENABLE() __HAL_RCC_AFIO_CLK_ENABLE()
/**
 * @brief 选择 USART1 引脚映射，当前关闭重映射以使用 PA9 和 PA10。
 * @note 换线时应按芯片 AFIO 复用表选择对应映射。
 */
#define UART1_AFIO_REMAP() __HAL_AFIO_REMAP_USART1_DISABLE()
/**
 * @brief USART1 对应的中断号。
 * @note 须与外设实例、IRQ 处理函数和启动向量表一致。
 */
#define UART1_IRQN USART1_IRQn


UART_HandleTypeDef uart1_handle;                                            /* UART1句柄 */

uint8_t uart1_rx_buf[UART1_RX_BUF_SIZE];                                    /* UART1接收缓冲区 */
uint16_t uart1_rx_len = 0;                                                  /* UART1接收字符长度 */

/**
 * @brief       重定义fputc函数
 * @note        printf函数最终会通过调用fputc输出字符串到串口
 */
int fputc(int ch, FILE *f)
{
    while ((UART1_INSTANCE->SR & 0X40) == 0);                                       /* 等待上一个字符发送完成 */

    UART1_INSTANCE->DR = (uint8_t)ch;                                               /* 将要发送的字符 ch 写入到DR寄存器 */
    return ch;
}

/**
 * @brief       串口1初始化函数
 * @param       baudrate: 波特率, 根据自己需要设置波特率值
 */
void uart1_init(uint32_t baudrate)
{
    /*UART1 初始化设置*/
    uart1_handle.Instance = UART1_INSTANCE;                                         /* USART1 */
    uart1_handle.Init.BaudRate = baudrate;                                  /* 波特率 */
    uart1_handle.Init.WordLength = UART_WORDLENGTH_8B;                      /* 字长为8位数据格式 */
    uart1_handle.Init.StopBits = UART_STOPBITS_1;                           /* 一个停止位 */
    uart1_handle.Init.Parity = UART_PARITY_NONE;                            /* 无奇偶校验位 */
    uart1_handle.Init.HwFlowCtl = UART_HWCONTROL_NONE;                      /* 无硬件流控 */
    uart1_handle.Init.Mode = UART_MODE_TX_RX;                               /* 收发模式 */
    HAL_UART_Init(&uart1_handle);                                           /* HAL_UART_Init()会使能UART1 */
}

/**
 * @brief       UART底层初始化函数
 * @param       huart: UART句柄类型指针
 * @note        此函数会被HAL_UART_Init()调用
 *              完成时钟使能，引脚配置，中断配置
 */
void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{
    GPIO_InitTypeDef gpio_init_struct;

    if (huart->Instance == UART1_INSTANCE)                                          /* 如果是串口1，进行串口1 MSP初始化 */
    {
        UART1_TX_GPIO_CLK_ENABLE();
        UART1_RX_GPIO_CLK_ENABLE();
        UART1_AFIO_CLK_ENABLE();
        UART1_AFIO_REMAP();                                       /* 配置USART1引脚复用映射 */
        UART1_PERIPHERAL_CLK_ENABLE();                                      /* 使能串口时钟 */

        gpio_init_struct.Pin = UART1_TX_GPIO_PIN;                                  /* 串口发送引脚号 */
        gpio_init_struct.Mode = UART1_TX_GPIO_MODE;                            /* 复用推挽输出 */
        gpio_init_struct.Pull = UART1_TX_GPIO_PULL;                                /* 上拉 */
        gpio_init_struct.Speed = UART1_TX_GPIO_SPEED;                      /* IO速度设置为高速 */
        HAL_GPIO_Init(UART1_TX_GPIO_PORT, &gpio_init_struct);
                
        gpio_init_struct.Pin = UART1_RX_GPIO_PIN;
        gpio_init_struct.Pull = UART1_RX_GPIO_PULL;
        gpio_init_struct.Speed = UART1_RX_GPIO_SPEED;                                 /* 串口RX脚 模式设置 */
        gpio_init_struct.Mode = UART1_RX_GPIO_MODE;
        HAL_GPIO_Init(UART1_RX_GPIO_PORT, &gpio_init_struct);                            /* 串口RX脚 必须设置成输入模式 */
        
        HAL_NVIC_EnableIRQ(UART1_IRQN);                                    /* 使能USART1中断通道 */
        HAL_NVIC_SetPriority(UART1_IRQN, 3, 3);                            /* 组2，最低优先级:抢占优先级3，子优先级3 */

        __HAL_UART_ENABLE_IT(huart, UART_IT_RXNE);                          /* 使能UART1接收中断 */
        __HAL_UART_ENABLE_IT(huart, UART_IT_IDLE);                          /* 使能UART1总线空闲中断 */
    }
}

/**
 * @brief       UART1接收缓冲区清除
 */
void uart1_rx_clear(void)
{
    memset(uart1_rx_buf, 0, sizeof(uart1_rx_buf));                          /* 清空接收缓冲区 */
    uart1_rx_len = 0;                                                       /* 接收计数器清零 */
}

/**
 * @brief       串口1中断服务函数
 * @note        在此使用接收中断及空闲中断，实现不定长数据收发
 */
void USART1_IRQHandler(void)
{
    uint8_t receive_data = 0;   
    if(__HAL_UART_GET_FLAG(&uart1_handle, UART_FLAG_RXNE) != RESET){        /* 获取接收RXNE标志位是否被置位 */
        if(uart1_rx_len >= sizeof(uart1_rx_buf))                            /* 如果接收的字符数大于接收缓冲区大小， */
            uart1_rx_len = 0;                                               /* 则将接收计数器清零 */
        HAL_UART_Receive(&uart1_handle, &receive_data, 1, 1000);            /* 接收一个字符 */
        uart1_rx_buf[uart1_rx_len++] = receive_data;                        /* 将接收到的字符保存在接收缓冲区 */
    }

    if (__HAL_UART_GET_FLAG(&uart1_handle, UART_FLAG_IDLE) != RESET)        /* 获取接收空闲中断标志位是否被置位 */
    {
        printf("recv: %s\r\n", uart1_rx_buf);                               /* 将接收到的数据打印出来 */
        uart1_rx_clear();
        __HAL_UART_CLEAR_IDLEFLAG(&uart1_handle);                           /* 清除UART总线空闲中断 */
    }
}

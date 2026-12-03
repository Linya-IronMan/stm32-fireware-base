# USART1 串口打印实验

在 `main()` 中调用 `experiment_uart_print();`。实验以 115200 波特率初始化 USART1，复位后从 0 开始，每隔约一秒用 `printf` 打印一次计数。[实验源码](uart_print.c)

## UART 是什么？为什么这个实验用的是 USART1？

**UART** 是 **Universal Asynchronous Receiver/Transmitter** 的缩写，中文叫“通用异步收发器”。发送端通过 TX 引脚把一个字节逐位发出，接收端通过 RX 引脚将这些位还原成字节。“异步”表示两端各自使用自己的时钟，接收端根据起始位和约定的波特率对数据采样。

STM32F103 的 **USART1** 是第 1 个通用同步/异步收发器，名称中多出的 **S** 代表 **Synchronous（同步）**。它支持同步和异步两种模式。本实验调用 `uart1_init(115200U)`，让 USART1 以异步模式工作，通过 PA9（TX）向 USB 转串口模块发送打印文本。

## macOS 软件准备

查看串口输出使用图形终端 **CoolTerm**。在作者官网的 CoolTerm 区域选择 macOS 的 **Intel/ARM** 版本，打开下载的 `.dmg`，将 `CoolTerm.app` 拖到“应用程序”。[CoolTerm 官网](https://freeware.the-meiers.org/#CoolTerm) · [macOS 安装包](https://freeware.the-meiers.org/CoolTermMac.dmg)

如果还需要在 Mac 上编译和烧录固件，按项目的构建说明配置 Arm GNU Toolchain 和 ST-Link 命令行工具。[项目构建说明](../../../Projects/GCC/README.md)

也可以用命令行观察输出。在终端运行 `ls /dev/cu.*` 找到模块端口，例如 `screen /dev/cu.usbserial-1110 115200` 可以打开本次实验的串口。切换到 CoolTerm 前，按 Ctrl+A，松开后按 K，再按 Y，退出 screen 并释放端口。

## 为什么 TX 和 RX 要交叉接线？

TX（Transmit）和 RX（Receive）都从各自设备的角度命名。发送端的 TX 驱动信号线，接收端的 RX 读取线上的电平，因此发送方向决定了接线。两端 GND 相连，才能用同一个参考电位判断高、低电平。

| 数据方向 | 发送端 | 接收端 | 用途 |
| --- | --- | --- | --- |
| 开发板 → Mac | STM32 PA9（USART1_TX） | USB 转串口模块 RXD | 在 CoolTerm 查看 `printf` 输出 |
| Mac → 开发板 | USB 转串口模块 TXD | STM32 PA10（USART1_RX） | 从 CoolTerm 向开发板发送数据时接入 |

## 接线与复现

1. 给开发板供电。使用 3.3 V 逻辑电平的 USB 转串口模块，将开发板 PA9（USART1_TX）接到模块 RXD，两端 GND 相连。只观察打印时，模块 TXD 可以悬空。
2. 打开 CoolTerm，在 **Options → Port** 中选择 USB 转串口模块对应的端口。本次实验使用 `usbserial-1110`，其他 Mac 上可通过插拔模块确认新增的端口名。设置为 115200 波特、8 位数据、无校验、1 位停止位（8N1），关闭流控，点击 **OK → Connect**。
3. 连接 ST-Link，在仓库根目录运行 `make flash`。复位后，终端预期逐行显示：

```text
Hello world ! USART1 count=0
Hello world ! USART1 count=1
Hello world ! USART1 count=2
```

## 为什么 printf 的文字会出现在 PA9？

`printf` 把计数格式化成文本。GCC 工程通过 Newlib 的 `_write` 把标准输出逐字符交给串口驱动的 `fputc`，驱动将字符写入 USART1 数据寄存器，外设再从 PA9 发出。每行结尾的 `\r\n` 让终端回到行首并换行。[Newlib 输出实现](../../../Projects/GCC/syscalls.c) · [USART1 驱动](../../../Drivers/SYSTEM/uart1/uart1.c)

## 为什么 CoolTerm 的波特率要和 STM32 一致？

UART 收发双方各自使用自己的时钟。发送 `Hello` 的首字母 `H` 时，STM32 先把 PA9 从高电平拉低，发出起始位。USB 转串口模块检测到这个下降沿，就按 CoolTerm 配置的波特率计时，在每个数据位的中间附近读取电平。相邻的两位如果都是 0，线上会持续保持低电平，接收端靠约定的位时长分辨出这是两位。

本实验调用 `uart1_init(115200U)`，每一位持续约 `1 秒 ÷ 115200 ≈ 8.68 µs`。接收端也设为 115200、8N1 时，就能依次读出 8 个数据位，还原出 `H` 的 ASCII 码 `0x48`。如果只把 CoolTerm 改成 9600，接收端会按每位约 104 µs 的节奏采样。这段时间足够 STM32 发出 12 位，因此接收端可能解出错误字符，也可能丢失整帧。

两端也可以都用 9600：把固件改为 `uart1_init(9600U)`，重新编译烧录，再将 CoolTerm 设为 9600，就能收到相同的文本。波特率决定位在线上持续多久，实验循环里的 `delay_ms(1000U)` 决定打印完一行后等待多久。

## 终端无输出或乱码时检查什么？

- **显示 Connected，但接收字节数一直为 0。** Connected 表示 CoolTerm 已打开所选端口。如果状态栏显示 `debug-console / 9600`，点击 **Disconnect**，选择 USB 转串口模块并设为 115200，再连接。若仍为空白，检查 PA9 到模块 RXD 的接线、共地和板上的固件。按下复位键后看到计数从 0 开始、每秒递增，就能确认收到的是本实验的输出。
- **整行文字都难以辨认。** 先核对固件和 CoolTerm 两端的波特率、数据位、校验位和停止位。本实验使用 115200、8N1。
- **计数可读，但每行末尾出现异常字符。** 在 CoolTerm 的 **View** 中切到 **Hex**。例如从 `count=31` 过渡到下一行 `Hello` 时，预期收到 `33 31 0D 0A 48`，其中 `0D 0A` 是回车和换行，`48` 是下一行的 `H`。若字节正确，切回 **Plain Text**，在 **Options → Terminal → Special Character Handling** 中取消勾选 **Ignore Line Feed Character** 和 **Convert Non-printable Characters**，再观察新收到的行。若字节不同，保留该段 Hex 数据，核对固件实际发送的行尾。

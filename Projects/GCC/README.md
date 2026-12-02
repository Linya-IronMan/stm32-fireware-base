# 在 Apple Silicon Mac 上编译

目标沿用 Keil 工程的 STM32F103C8：Cortex-M3、64 KiB Flash、20 KiB RAM。

在项目根目录运行：

```sh
make -j8
make size
make clean
```

产物位于 `build/`：`stm32f103.elf`（调试）、`stm32f103.hex`、`stm32f103.bin`（固件）以及 `.map`（链接布局）。原有 `Output/` 中的 Keil 固件不覆盖。

Makefile 优先使用 PATH 中的 `arm-none-eabi-gcc`；否则使用 `~/.local/opt/arm-gnu-toolchain/bin`。本机使用 Arm 官方 14.2.Rel1 的 darwin-arm64-arm-none-eabi 工具链。其他安装位置可显式指定：

```sh
make -j8 GCC_PATH=/path/to/toolchain/bin
```

## 构建文件

- 根目录 `Makefile`：沿用 Keil 工程的 C 源文件清单、头文件路径、`USE_HAL_DRIVER` 和 `STM32F103xB` 宏；额外编译 GNU 启动代码和 Newlib 接口。
- `startup_stm32f103xb.S`：将工程自带 ST 的 STM32F103xB 启动向量表移植到 GNU 汇编；复制 `.data`、清零 `.bss`，随后调用 `SystemInit`、C 运行库初始化和 `main`。原 Keil 工程引用的是 STM32F101 启动文件，GNU 构建使用与目标芯片一致的 STM32F103 向量表。
- `STM32F103C8Tx_FLASH.ld`：按 64 KiB Flash、20 KiB RAM 链接；保留 512 字节堆和 1024 字节栈，链接时检查 RAM 容量。
- `syscalls.c`：Newlib 接口；`printf` 输出通过 `_write` 接入原有 UART `fputc`，使用前仍需调用 `uart1_init`。堆分配限制在链接脚本保留的区域内；标准输入和文件系统未实现。
- `../../Drivers/CMSIS/Include/cmsis_gcc.h`：补齐原工程缺失的 GCC 支持头文件，来源为 Arm 官方 CMSIS_5 的固定标签 5.4.0：
  <https://github.com/ARM-software/CMSIS_5/blob/5.4.0/CMSIS/Core/Include/cmsis_gcc.h>

业务源码和 Keil 工程文件保留原样，包括现有文件编码。新增构建文件为 UTF-8。

## 验证边界

已完成交叉编译和链接，检查固件容量、复位/栈向量、SysTick 与 USART1 中断入口、未解析符号和 HEX 校验和。编译通过不等于硬件验证；尚未烧录。

原代码使用外部 8 MHz 晶振、PLL 倍频到 72 MHz，以及 PB8 低电平点亮 LED。实际上板效果需开发板电路与这些设置相符。

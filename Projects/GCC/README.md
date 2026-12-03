# 在 Apple Silicon Mac 上编译

目标芯片为 STM32F103C8：Cortex-M3、64 KiB Flash、20 KiB RAM。

在项目根目录运行：

```sh
make -j8
make size
make compile_commands  # 生成 clangd 使用的 compile_commands.json
make docs       # 生成 BSP/SYSTEM 驱动 API 文档
make clean
```

`make compile_commands` 使用 Make 输出完整构建命令列表，再由 Bear 转换为编译数据库，不会执行编译。生成的 `compile_commands.json` 位于项目根目录，供 clangd 自动读取。首次使用前运行 `make install` 安装 Brewfile 中声明的工具。

固件产物位于 `build/`：`stm32f103.elf`（调试）、`stm32f103.hex`、`stm32f103.bin`（固件）以及 `.map`（链接布局）。运行 `make docs` 可生成驱动 HTML 文档到 `build/doxygen/html/` 并自动打开首页，需要安装 Doxygen 和 Python 3。浏览器命令可通过 `BROWSER` 覆盖。

Makefile 优先使用 `~/.local/opt/arm-gnu-toolchain/bin` 中的完整 Arm GNU Toolchain；该目录不存在时使用 PATH 中的 `arm-none-eabi-gcc`。Brewfile 通过 `gcc-arm-embedded` cask 安装包含 Newlib 的完整工具链。其他安装位置可显式指定：

```sh
make -j8 GCC_PATH=/path/to/toolchain/bin
```

## 构建文件

- 根目录 `Makefile`：定义 C 源文件清单、头文件路径、`USE_HAL_DRIVER` 和 `STM32F103xB` 宏，并构建 GNU 启动代码和 Newlib 接口。
- `startup_stm32f103xb.S`：使用 ST 提供的 STM32F103xB 启动向量表；复制 `.data`、清零 `.bss`，随后调用 `SystemInit`、C 运行库初始化和 `main`。
- `STM32F103C8Tx_FLASH.ld`：按 64 KiB Flash、20 KiB RAM 链接；保留 512 字节堆和 1024 字节栈，链接时检查 RAM 容量。
- `syscalls.c`：Newlib 接口；`printf` 输出通过 `_write` 接入原有 UART `fputc`，使用前仍需调用 `uart1_init`。堆分配限制在链接脚本保留的区域内；标准输入和文件系统未实现。
- `../../Drivers/CMSIS/Include/cmsis_gcc.h`：补齐原工程缺失的 GCC 支持头文件，来源为 Arm 官方 CMSIS_5 的固定标签 5.4.0：
  <https://github.com/ARM-software/CMSIS_5/blob/5.4.0/CMSIS/Core/Include/cmsis_gcc.h>

业务源码保留原样，包括现有文件编码。新增构建文件为 UTF-8。

## 验证边界

当前源码已完成交叉编译和链接。PWM 与 LED 渐变驱动的实际波形及上板效果，需在对应硬件上验证。此前固件曾通过 ST-Link 烧录和写入校验。

原代码使用外部 8 MHz 晶振、PLL 倍频到 72 MHz，以及 PB8 低电平点亮 LED。实际上板效果需开发板电路与这些设置相符。

# 项目维护说明

## 项目概况

本仓库维护 STM32F103C8（Cortex-M3）LED 示例，使用 GNU Arm Embedded Toolchain、GNU Make 和 STM32 HAL。当前示例通过 TIM4_CH3 在 PB8 输出 PWM，控制低电平点亮的 LED1 渐亮和渐暗。

## 文档入口

`docs/index.md` 是本项目的文档访问索引，也是查找项目说明、驱动说明和操作流程的首要入口。开始维护或新增文档前，先检查该索引，避免重复编写已有内容。

新增、移动或重命名项目文档时，必须同步更新 `docs/index.md`，提供准确的相对链接和简短用途说明。索引只维护文档链接和简短用途说明，链接应与仓库中的实际文档保持一致。详细构建说明放在 `Projects/GCC/README.md`，驱动连线规范放在 `docs/driver-maintenance.md`，索引负责引导访问，不复制整篇说明。

## 代码组织

- `Users/main.c`：系统初始化和当前应用逻辑。
- `Drivers/BSP/`：板级外设驱动。每个驱动在独立子目录中维护 `.c` 与 `.h` 文件。
- `Drivers/SYSTEM/`：延时、系统时钟和串口等通用支持代码。
- `Drivers/STM32F1xx_HAL_Driver/` 与 `Drivers/CMSIS/`：芯片厂商 HAL、CMSIS 文件。修改这些文件前，确认是否能通过现有接口完成需求。
- `Projects/GCC/`：GNU 启动代码、链接脚本和 Newlib 系统调用。
- 根目录 `Makefile`：唯一的项目构建入口和 C 源文件清单。新增 `.c` 文件时，同时更新 `C_SOURCES`；需要额外 HAL 模块时，将相应驱动源文件加入清单。
- `build/`：自动生成的构建产物，已由 `.gitignore` 排除，不作为源码维护。

## 硬件与驱动约束

- 目标配置为 STM32F103C8，Flash 64 KiB、SRAM 20 KiB。链接脚本中的存储器布局应与目标芯片保持一致。
- 系统时钟代码假设外部晶振为 8 MHz，并将系统时钟配置为 72 MHz。依赖时钟频率的定时器、延时和串口参数应据此核算。
- LED1 使用 PB8，低电平点亮。当前 PWM 驱动占用 TIM4_CH3/PB8。新增外设功能前检查引脚复用和定时器资源冲突。
- PWM 占空比接口范围为 0 至 1000，表示千分比。修改引脚映射、计数器预分频、自动重装载值或极性时，同步更新驱动配置宏及 `docs/driver-maintenance.md`。
- HAL 外设初始化失败时应有明确处理。中断和 DMA 功能必须同时核查向量表、IRQ 处理程序和构建源文件。

## 构建与验证

在仓库根目录使用 Make：

```sh
make -j8     # 增量编译，生成 ELF、HEX 和 BIN
make size    # 查看程序占用
make probe   # 探测 ST-Link 和目标芯片
make docs    # 生成并打开 BSP/SYSTEM 驱动 Doxygen 文档
make flash   # 编译、探测、烧录 BIN 并复位目标
make clean   # 删除 build/ 构建目录
```

修改后至少运行 `make -j8`。涉及烧录流程时可运行 `make probe` 验证调试器连接。仅编译成功只能证明源码已构建，不代表板上行为已验证。报告硬件效果时应基于实际烧录和观测结果。

新增或调整驱动接口时，保持头文件声明、实现、调用方和 Makefile 源文件清单一致。硬件连线配置集中放在对应驱动文件顶部的 `#define` 中，每个配置宏都要紧邻使用 Doxygen 文档块注释，说明用途、单位或映射关系，具体要求见 `docs/driver-maintenance.md`。代码应清晰可读，避免与现有板级引脚配置冲突。保留未涉及源码的既有编码和换行格式，新建文件使用 UTF-8。

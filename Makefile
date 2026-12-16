# 目标芯片为 STM32F103C8，内核 Cortex-M3，配置 64 KiB Flash 和 20 KiB RAM。
# 在项目根目录执行 make。若交叉编译工具链不在默认位置，可通过 GCC_PATH 指定。
TARGET := stm32f103
BUILD_DIR := build
PREFIX := arm-none-eabi-
# 优先使用独立安装的完整 Arm GNU Toolchain，否则使用 PATH 中的工具链。
GCC_PATH ?= $(if $(wildcard $(HOME)/.local/opt/arm-gnu-toolchain/bin/$(PREFIX)gcc),$(HOME)/.local/opt/arm-gnu-toolchain/bin)
ifneq ($(strip $(GCC_PATH)),)
TOOL_PREFIX := $(GCC_PATH)/$(PREFIX)
else
TOOL_PREFIX := $(PREFIX)
endif
CC := $(TOOL_PREFIX)gcc
OBJCOPY := $(TOOL_PREFIX)objcopy
SIZE := $(TOOL_PREFIX)size
# ST-Link 检测与烧录工具，可通过 make 变量指定其他可执行文件路径。
ST_INFO ?= st-info
ST_FLASH ?= st-flash
FLASH_ADDRESS ?= 0x08000000
DOXYGEN ?= doxygen
BROWSER ?= open
# 编译和汇编均针对 Cortex-M3 Thumb 指令集，浮点 ABI 使用软件实现。
CPU_FLAGS := -mcpu=cortex-m3 -mthumb -mfloat-abi=soft
# HAL 驱动配置及芯片型号宏，与 Keil 工程保持一致。
CPPFLAGS := -DUSE_HAL_DRIVER -DSTM32F103xB
CPPFLAGS += -IDrivers/CMSIS/Device/ST/STM32F1xx/Include -IDrivers/STM32F1xx_HAL_Driver/Inc -IDrivers/CMSIS/Include -IDrivers -IUsers -IDrivers/SYSTEM/delay -IDrivers/SYSTEM/sys -IDrivers/SYSTEM/uart1 -IDrivers/BSP/led -IDrivers/BSP/pwm
CPPFLAGS += -IDrivers/BSP/button_time
# 参与构建的用户程序、系统支持代码和 HAL 驱动源文件。
C_SOURCES := Projects/GCC/syscalls.c \
	Users/main.c \
	Users/experiments/pwm_breathing/pwm_breathing.c \
	Users/experiments/pwm_breathing/pwm_breathing_for.c \
	Users/experiments/uart_print/uart_print.c \
	Users/experiments/button_time/button_time.c \
	Users/stm32f1xx_it.c \
	Drivers/CMSIS/Device/ST/STM32F1xx/Source/Templates/system_stm32f1xx.c \
	Drivers/BSP/led/led.c \
	Drivers/BSP/pwm/pwm.c \
	Drivers/BSP/button_time/button_time.c \
	Drivers/SYSTEM/delay/delay.c \
	Drivers/SYSTEM/sys/sys.c \
	Drivers/SYSTEM/uart1/uart1.c \
	Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal.c \
	Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_cortex.c \
	Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_dma.c \
	Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_gpio.c \
	Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_gpio_ex.c \
	Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_uart.c \
	Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_usart.c \
	Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_tim.c \
	Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_tim_ex.c \
	Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_rcc.c \
	Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_rcc_ex.c
ASM_SOURCES := Projects/GCC/startup_stm32f103xb.S
LDSCRIPT := Projects/GCC/STM32F103C8Tx_FLASH.ld
# 优化固件体积并启用警告；链接时移除未使用段并报告 Flash/RAM 占用。
CFLAGS := $(CPU_FLAGS) -std=gnu11 -Os -g3 -Wall -ffunction-sections -fdata-sections -fno-common
ASFLAGS := $(CPU_FLAGS) -g3
LDFLAGS := $(CPU_FLAGS) -T$(LDSCRIPT) --specs=nano.specs -nostartfiles
LDFLAGS += -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--gc-sections,--print-memory-usage,-z,noexecstack
OBJECTS := $(addprefix $(BUILD_DIR)/,$(C_SOURCES:.c=.o) $(ASM_SOURCES:.S=.o))
DEPS := $(OBJECTS:.o=.d)

.DEFAULT_GOAL := all
.PHONY: all install compile_commands clean size probe flash docs
# 默认生成 ELF、Intel HEX 和 BIN 三种固件格式。
all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin

# 将目标文件链接为 ELF，并输出 Flash/RAM 占用统计。
$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) $(LDSCRIPT) Makefile
	$(CC) $(OBJECTS) $(LDFLAGS) -Wl,--start-group -lc -lm -Wl,--end-group -o "$@"
	$(SIZE) "$@"

# 编译 C 源文件，并生成头文件依赖信息供后续增量构建使用。
$(BUILD_DIR)/%.o: %.c Makefile
	@mkdir -p "$(@D)"
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c "$<" -o "$@"

# 汇编启动文件，并生成对应的头文件依赖信息。
$(BUILD_DIR)/%.o: %.S Makefile
	@mkdir -p "$(@D)"
	$(CC) $(CPPFLAGS) $(ASFLAGS) -MMD -MP -c "$<" -o "$@"

# 从 ELF 文件导出 Intel HEX 格式固件。
$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf
	$(OBJCOPY) -O ihex "$<" "$@"

# 从 ELF 文件导出适合直接烧录的原始 BIN 固件。
$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf
	$(OBJCOPY) -O binary "$<" "$@"

# 单独查看 ELF 文件的代码、数据和内存占用统计。
size: $(BUILD_DIR)/$(TARGET).elf
	$(SIZE) "$<"

# 根据根目录 Brewfile 安装项目所需的 Homebrew 工具。
install:
	@command -v brew >/dev/null 2>&1 || { echo "错误：未找到 Homebrew，请先安装 Homebrew。" >&2; exit 1; }
	brew bundle install --file=Brewfile

# 将完整构建的 Make 命令列表转换为供 clangd 使用的编译数据库。
compile_commands:
	@command -v bear >/dev/null 2>&1 || { echo "错误：未找到 Bear，请先运行 make install。" >&2; exit 1; }
	@mkdir -p "$(BUILD_DIR)"
	$(MAKE) -Bn all > "$(BUILD_DIR)/compile_commands.sh"
	bear parse-sh --input "$(BUILD_DIR)/compile_commands.sh" --output compile_commands.json
	@$(RM) "$(BUILD_DIR)/compile_commands.sh"

# 检测已连接的 ST-Link 和目标芯片信息。
probe:
	$(ST_INFO) --probe

# 先构建固件，再检测 ST-Link 并烧录 BIN，最后复位目标芯片。
flash: all
	$(ST_INFO) --probe
	$(ST_FLASH) --reset write $(BUILD_DIR)/$(TARGET).bin $(FLASH_ADDRESS)

# 使用 Doxygen 生成 BSP/SYSTEM 驱动参考文档并打开首页。
docs:
	$(DOXYGEN) Doxyfile
	$(BROWSER) "$(BUILD_DIR)/doxygen/html/index.html"

# 删除整个构建目录及其中的中间文件和固件产物。
clean:
	$(RM) -r "$(BUILD_DIR)"

# 加载编译器生成的依赖文件，使头文件修改触发相关源文件重编译。
-include $(DEPS)

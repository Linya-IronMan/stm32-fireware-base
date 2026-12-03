# 实验维护说明

`Users/experiments/` 按实验主题建目录。同一实验的多种实现放在同一目录，各用独立的源文件和入口函数，共用一份 `README.md`。公共头文件 `experiments.h` 放在各子目录的上一级，集中声明实验入口。`main()` 负责初始化 HAL、配置系统时钟，再调用选中的入口。

给已有实验增加实现时，在原目录添加源文件，将入口声明加入 `experiments.h`，将源文件路径加入 Makefile 的 `C_SOURCES`，并在该实验的 README 中补充入口、源码链接和相关问题。[PWM 呼吸灯实验记录](../Users/experiments/pwm_breathing/README.md)

## 切换或复现已有实验

1. 在公共头文件中找到要运行的实验入口。[查看实验入口声明](../Users/experiments/experiments.h)
2. 在 `main()` 的时钟初始化之后，将当前实验调用替换为目标入口。例如，复现 PWM 呼吸灯时使用 `experiment_pwm_breathing();`。当前呼吸灯入口会持续循环，因此每次只挂载一个实验。[查看调用位置](../Users/main.c)
3. 在仓库根目录运行 `make -j8` 构建固件。要验证板上效果，连接 ST-Link 和目标板后运行 `make flash`。呼吸灯实验的预期现象是 PB8 上的 LED1 循环渐亮、渐暗。[驱动连线说明](driver-maintenance.md)

## 新增实验

以新增名为 `led_blink` 的实验为例：

1. 新建 `Users/experiments/led_blink/led_blink.c`，包含 `experiments/experiments.h` 和所用驱动的头文件，定义入口 `void experiment_led_blink(void)`。在函数中调用驱动初始化接口并实现闪烁循环。[呼吸灯实验源码](../Users/experiments/pwm_breathing/pwm_breathing.c)
2. 在 `experiments.h` 中添加声明 `void experiment_led_blink(void);`，并用一行注释说明实验用途。[公共头文件](../Users/experiments/experiments.h)
3. 在根目录 Makefile 的 `C_SOURCES` 中添加 `Users/experiments/led_blink/led_blink.c`。如果实验引入了新的驱动源文件，也将相应路径加入清单。[构建源文件清单](../Makefile)
4. 在实验目录内创建 `README.md`，写明入口和预期现象。调试过程中可随手追加问题、当时的参数、尝试过的办法和实际观察。将实验记录加入[文档索引](index.md)。
5. 按上一节切换到 `experiment_led_blink();` 并构建。以后要重新运行呼吸灯，只需切回它的入口并重新构建、烧录。

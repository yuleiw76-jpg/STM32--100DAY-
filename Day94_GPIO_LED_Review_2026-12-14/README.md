# Day94｜第一章复学 · 跑马灯与 GPIO

**学习日期**　2026 年 12 月 14 日

我回到第一章第一节《跑马灯》，用以前的例程重新走了一遍从 GPIO 初始化到灯实际亮灭的过程。最初的练习保存在 [Day01](../Day01_LED/README.md)，这次记录复学、代码问答和一次本人上板验证。

## 一次只改一个延时

板载 LED 的正端通过电阻接 3.3 V，另一端接 PC13。例程拉低 PC13 时灯亮，拉高时灯灭。一个亮灭周期包含两处延时，原例程各为 100 ms，合计约 200 ms，对应约 5 Hz。手册把其中一段的 100 ms 写成了完整周期，根据主循环应将两段相加。[主函数讲解](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcnke12URPULinbjEdt4y4Ftf) · [板载 LED 电路](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcn9ogpN9RfgBP9SR22vZ5Mqd)

我先预测只把第一处延时改成 500 ms 后，灯会亮 500 ms、灭 100 ms，再进行上板练习并反馈成功。上述毫秒数是练习的程序预期。具体测时、复位行为和烧录日志待补。

## 从配置结构体到 GPIO 引脚

| 当天练习 | 我的作答 |
| --- | --- |
| 声明与访问结构体 | 讲解后，无额外提示写出 `cfg.GPIO_Mode = GPIO_Mode_Out_PP;`，并复述用 `typedef` 得到类型名、用点号访问成员。 |
| 指针访问成员 | 给定 `p = &cfg`，独立将 `p->GPIO_Pin` 改写为 `cfg.GPIO_Pin`。 |
| 配置何时生效 | 找到 `GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;` 的参数赋值和 `GPIO_Init(GPIOC, &GPIO_InitStructure);` 的应用调用。 |
| 从 PC13 换到 PB12 | 在已给出 `GPIO_Pin_12` 的条件下，独立把外设时钟使能参数和 `GPIO_Init()` 的端口都改成 GPIOB。本题按源码推演。 |
| 在三个文件间追踪 `LED_Init()` | 独立指出 `led.h` 声明、`led.c` 实现、`main.c` 调用。 |

## 闪烁频率与 GPIO 输出速度

最后我追问了手册里的 30 Hz 和 `GPIO_Speed_50MHz`。闪烁频率按 PC13 高、低电平持续时间的总和计算。GPIO 输出速度会影响电平跳变时的上升沿和下降沿，跑马灯的亮灭节拍仍由两处延时控制。能否看出闪烁与亮度和观察条件有关。STM32F103C8T6 的 PC13～PC15 输出速度按原厂限制应选不超过 2 MHz，本实验讨论了改用 `GPIO_Speed_2MHz`，留存工程的 `led.c` 仍为教材例程的 50 MHz 设置。[ST GPIO 说明](https://wiki.st.com/stm32mcu/wiki/Getting_started_with_GPIO#GPIO_(pin)_output-speed_configuration) · [STM32F103C8T6 数据手册](https://www.st.com/resource/en/datasheet/stm32f103c8.pdf#page=33) · [闪烁感知综述](https://pubmed.ncbi.nlm.nih.gov/34684133/)

## 配套工程与验证记录

用 Keil µVision 打开 [Code/USER/LED.uvprojx](Code/USER/LED.uvprojx)。原工程目标为 STM32F103C8，配置为 ARMCC 5.06 update 6（build 750）与 STM32F1xx DFP 2.2.0。随附教材配套工程源码和原有版权说明。本版程序控制 PC13，旧注释里的延时数值及[原说明](Code/README.TXT)中的 PA8／PD2 双灯接法需结合当前源码辨认。

| 证据 | 当前记录 |
| --- | --- |
| 静态核对 | 配套工程 14 个文件引用、7 个头文件目录齐全。归档时 [main.c](Code/USER/main.c#L15) 保存为低电平 500 ms、高电平 8 ms，推算周期约 508 ms、频率约 1.97 Hz。 |
| 编译 | 本机原工程 12 月 14 日 21:56 的 Keil 增量构建日志记录重新编译 `main.c`、链接并生成 HEX，0 错误、0 警告。上传包副本的全量重编结果待记录。 |
| 软件测试 | 本轮没有独立的软件测试结果。 |
| 硬件验证 | 本人反馈先预测再进行的亮灭练习上板成功。归档时 500／8 ms 源文件与该次实板运行版本的对应关系待核，未记录精确灯效测值。 |

下一次从第一章第二节[《按键》标题](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcn85idK5j0sVq5m4Nx1aat6e)开始。

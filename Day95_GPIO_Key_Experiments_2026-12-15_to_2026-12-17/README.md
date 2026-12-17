# Day95｜第一章复学 · 按键与三项实板练习

学习日期为 2026 年 12 月 15 日和 17 日。本轮完成《二、按键》，用 STM32F103C8T6 按键实验工程验证了三种按键与 LED 逻辑。

## 阅读与问答

- 12 月 15 日从节标题读到 `main()` 中的 `u8 a;`，对照了接线和原理图。当天有阅读记录。[12 月 15 日日结](README_2026-12-15.md)
- 12 月 17 日从按键初始化和主循环变化继续，先对照 PB4、PB5 的上拉输入，再追 `PBin`、`KEY_Scan`、消抖、连按和节末三个练习。飞书 CLI 分别核对了版本 89765 和 90479 的相关范围。[12 月 17 日起点](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcnBjygMiVlk80w5L6OxG7GCc) · [原文练习](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#EBand3zoto6H3ZxJLrWcv1SLnpc) · [本节结尾](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#WKcXdR3tYo3evwxLb4ccjwsenzc)
- **独立答对**　K1 接 PB4、K2 接 PB5，按下读低、松开读高。看过 `PBin(4)` 的讲解后，自行写出 `a = PBin(5);`。能推演 `KEY_Scan(0)` 持续按住时只上报一次，以及两个键都松开后 `key_up` 恢复为 1。K1 点亮 PC13 的低有效 LED，K2 熄灯。
- **经提示澄清**　带参宏定义写形参，调用时传入引脚编号。`KEY_Scan(1)` 每次先把 `key_up` 置 1，确认按键后再清 0。本人独立判断稳定按住的 K1 会连续返回 1，第二次调用的赋值顺序经讲解更正。
- **已讲但待验证**　带参宏定义的独立书写、`KEY_Scan(1)` 的实板重复事件。JTAG/AFIO 重映射和头文件保护宏本轮未做单项自测。下一节尚未开始。

## 三项实板练习

| 练习 | 实现和排查过程 | 本人反馈 |
| --- | --- | --- |
| 长按 K1 才点亮 | 每 10 ms 确认仍按住再加一，累计 100 次点亮。计数清零挪到等待循环之外，达到阈值后退出。之后将间隔改成 50 ms。 | 两版均有成功反馈。改成 50 ms 后需按更久。约 1 秒和 5 秒是按参数估算。 |
| K1 按一下，约 5 秒后自动熄灯 | 先试单次 `delay_ms(9000)`，发现灯亮远短于预期。调整为循环调用五次 `delay_ms(1000)`，最后熄灯。 | 首次 9000 ms 代码下本人估计最多约 3 秒。分段方案上板成功。 |
| 松开 K1 后，LED 按接近按住的时长点亮 | 每 20 ms 检查一次，完整区间计 20 ms，检测到释放的区间按中点估 10 ms。每次按下前清零。长按时同样遇到单次延时范围，改成每次延时 1000 ms 后扣除该段，最后补上剩余毫秒。 | 短按版本成功。发现长按结果异常后调整分段，重新上板也反馈成功。精确计时及多组误差待测。 |

## 为什么要拆分延时

配套工程裸机版 `delay_ms()` 将毫秒数换算成计数值，再一次写入 SysTick 的 24 位 `LOAD`。以工程的 HCLK 72 MHz、SysTick 时钟 HCLK / 8 计算，每毫秒需要约 9000 个计数，单次范围约 1.86 秒。写入 9000 ms 对应的计数会超出范围。把长延时拆成 1000 ms 段，再处理余数，可让每次写入都落在范围内。该阈值是按源码和时钟配置推算的。[延时代码](Code/SYSTEM/delay/delay.c) · [ST Cortex-M3 编程手册](https://www.st.com/resource/en/programming_manual/pm0056-stm32f10xxx20xxx21xxxl1xxxx-cortexm3-programming-manual-stmicroelectronics.pdf#page=152)

## 工程与验证

- **工程入口**　[Keil 工程](Code/USER/LED.uvprojx)及工程引用的完整源码已随档保留。当前保存的版本运行 K1 点亮、K2 熄灭。三题代码留在 `main.c` 注释中，可分别启用。[等时亮灯](Code/USER/main.c#L24) · [自动熄灯](Code/USER/main.c#L45) · [长按点亮](Code/USER/main.c#L56)
- **静态核对**　15 个 Keil 文件引用和 8 个头文件搜索目录均存在。归档保留源码、工程文件及原有授权声明。
- **编译**　12 月 17 日原工程的 Keil 本机增量构建记录显示 0 错误、4 个未使用变量警告，生成了 HEX。归档副本的全量构建和三个练习固件与原日志的一一对应待证。
- **软件测试**　没有单独的仿真或自动化测试记录。
- **硬件实测**　三项练习由本人在 STM32F103C8T6 按键实验板上运行并反馈现象。精确时长、边界数据和长按题的时间误差未逐项记录。

下次从第一章第三节[《如何自己添加代码文件》](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcnzja6KykivKIFjv626aMJz9)标题开始。

# Day96｜第一章复学 · 定时器中断与 STM32 标准库

学习日期为 2026 年 12 月 18 日、19 日。复学范围是第一章「四、定时器中断」及「四、（补）STM32标准库」。在 STM32F103C8T6 按键实验板上完成 TIM3 中断开关对照，以及 K1 开始闪烁、K2 停闪的练习。

## 12 月 18 日｜定时器中断

- 从开头的 `main()` 和 LED 现象读到 `TIM3_IRQHandler()`，再读 `PSC`、`ARR`、`CNT` 图，最后读完中断使能、NVIC 配置和节末练习。本人独立判断主循环延时从 100 ms 改成 500 ms 不影响 TIM3 的闪烁节奏，并指出中断执行完回到原来的延时位置。[节标题](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcnayrHOlqJBiLodfIaFVWSOg) · [本节结尾](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#NydsdBW9loOAlAxYvebcUpHgnxh)
- 本人根据 `TIM3_Init(20000-1, 720-1)` 独立列出了 `720 ÷ 72 MHz × 20000`。按本例时钟配置，每 10 µs 计数一拍，每 0.2 s 翻转一次 LED，完整亮灭周期为 0.4 s，频率为 2.5 Hz。助手补充了 `PSC+1`、从 0 开始的 `ARR+1`，以及翻转间隔和完整闪烁周期的区别。这些数字按配置推算。
- 本人独立识别 `TIM_Cmd(TIM3, ENABLE)` 的启动作用。经讲解区分 `TIM_ITConfig()` 允许 TIM3 发出更新中断请求，以及 `NVIC_Init()` 使 CPU 能响应 TIM3 通道。本人随后上板对照，NVIC 通道设为 `DISABLE` 时 LED 停止闪烁，改回 `ENABLE` 后恢复。该对照观察的是 LED，未单独测量 `CNT`。

## 12 月 19 日｜按键运行状态和标准库

- 本人追问更新标志在哪一行被置位。正常计数溢出时，硬件设置 `TIM3->SR.UIF`，中断服务函数用 `TIM_ClearITPendingBit()` 清除。初始化阶段 `TIM_TimeBaseInit()` 也会写 `EGR.UG` 生成更新事件。本人据此区分了硬件更新标志和自己定义的 `blink_mode`，经讲解纠正了把清 `UIF` 放在闪烁分支里的想法。
- 板上可用软件控制的是 PC13 LED，另一颗是电源指示灯。本人将 `key.c`、`key.h` 移入定时器工程，并编写了 `main()` 与 TIM3 中断共享的 `volatile` 状态。审查发现每轮直接用扫描结果覆盖状态会把它清回 0，K2 分支的 `LED=0` 也写反。本人保留只有有效按键才更新状态的逻辑，并将 K2 分支改为 `LED=1`。中断先清 `UIF`，再根据状态翻转或熄灯。
- 本人按顺序上板核对，点按 K1 松手后仍然闪，K2 熄灯并保持熄灭，再按 K1 恢复闪烁。本人反馈与预期一致。初版代码、修正和上板均由本人操作，助手提供审查和解释。
- 补充篇从 `FWLib` 的目录结构读到 Keil 添加源文件，再读完标准库与 CubeMX 的讨论。本人独立说明 `.h` 声明接口、`.c` 提供实现，并指出读取库函数可以弄清外设参数和开关怎样写入。助手补充了编译与链接的分工，以及 CubeMX 生成初始化代码、应用行为仍需编写的区别。[补充篇标题](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcnQtV6RxlkZdBfNauVtyLzcd) · [末尾讨论](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#WG80dCTNqo7fTWxSPJVcFOHznvg)

## 工程与验证

| 证据 | 本轮结果 |
| --- | --- |
| 静态核对 | 已核对 17 个 Keil 文件引用和 9 个头文件搜索目录。归档源文件与原工程逐个比对。 |
| 编译 | 原工程 12 月 19 日 21:14 的 Keil 增量构建重新编译了 `tim.c`、`main.c`，0 错误、0 警告，生成 HEX。归档副本全量构建待证。 |
| 软件测试 | 暂无独立仿真或自动化测试记录。 |
| 硬件实测 | 本人完成 NVIC 开关对照，以及 K1 启动闪烁、K2 熄灯、K1 重启闪烁的验收。具体闪烁频率和 K2 响应时间未测。 |

[打开 Keil 工程](Code/USER/LED.uvprojx) · [主循环](Code/USER/main.c#L20) · [TIM3 中断服务函数](Code/HARDWARE/TIM/tim.c#L33) · [按键初始化](Code/HARDWARE/KEY/key.c#L10)

**关于 PB4**　原按键工程和当前归档的 `key.c` 均只显式开启 GPIOB 时钟后调用 JTAG 重映射，未见显式开启 AFIO。当前保留本人上板成功后保存的版本。STM32F1 重映射按原厂要求应先使能 AFIO，实板对照中未读取 `AFIOEN` 或单测独立掉电重启后的 PB4 状态。[ST 重映射说明](https://community.st.com/stm32-mcus-products-25/stm32cube-not-calling-hal-afio-remap-swj-nojtag-in-the-right-order-100444)

**下一节**　从第一章[《五、PWM 控制舵机》](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcnfMTWfKUr2HD5If1QNtMDtf)标题开始，先自读一组。第三节《如何自己添加代码文件》本轮只用到相关操作，整节复学另记待补。

# Day98｜第一章复学 · 红外寻迹与丢线处理

学习日期为 2026 年 12 月 25 日。

第一章第八节《循迹小车之红外寻迹传感器》。我用配套工程追踪五路输入怎样控制舵机，重点判断黑线消失后程序会向 TIM1 写入什么值。飞书版本 90480，阅读从节标题安排到节末总结。实际作答停在图 221 的丢线分支和 `CCR1` 推演。

| 手册定位 | 本人作答与掌握证据 |
| --- | --- |
| [实验效果与安装图](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcnDFkf9PmLfLGMgGPhdiFm6g) · [五组对照图](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcn1WpTwgddQbFjcJfk0PXLlI) | 对照传感器和舵机臂认出可以从舵机方向反推黑线位置。三组照片的具体朝向由助手核图说明。 |
| [接线与反射](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcnszMXxpCaVhhI5sMdWTfM7d) · [循迹原理](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcndIZZ4qLaJ1g3qQhGPgOVeb) | 独立判断本例黑胶带上接收管关断、输出低电平，独立写出居中时从 OUT1 到 OUT5 为 `11011`。助手补充 OUT3 对应 PA6，并澄清黑面反射较弱，实际模块的电平极性应按型号确认。 |
| [图 217、218 与 extern](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcnKc48vmtXMNmI6AvhvOzxOc) | 本人能追踪扫描、传参和 PWM 输出。初答把形参改动对全局变量的影响归因于函数无返回值。经讲解，在假设函数中直接写 `track_error = 2` 时，答对主循环会读到 2。代码中 `extern` 声明共享的全局量，`t_error` 是值传递的形参。 |
| [图 219、220 与浮空输入](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#P991dvyzJoLAU8xc4YFcWLOwn4f) | 在 PA6 浮空、外部无确定驱动和上下拉的条件下，本人独立判断电平不确定。错误读为低电平可能导致误判，属于推演。 |
| [图 221 与偏差处理](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcnT1WNcQCXXC5B8DfS9fQmQO) · [节末总结](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#SWj3djFCBoTsgixSi0acoAdMn8f) | 本人独立算出 `10111 → 11111` 后，`CCR1` 目标值仍为 `1000`。第一轮 `track_error = -1`，第二轮没有匹配，直接返回。主循环继续调用舵机函数，代入 `1500 + 500 × (-1)`。 |

## 工程与验证范围

- **静态核对**　本人指定的「7.红外循迹」工程与历史 Day09 的三个关键文件逐字节一致。已核对 17 个工程引用和 9 个包含路径。[入口工程](Code/USER/LED.uvprojx) · [主循环](Code/USER/main.c#L17) · [五路映射](Code/HARDWARE/TRACK/track.h#L5) · [扫描函数及偏差值](Code/HARDWARE/TRACK/track.c#L39) · [舵机比较值](Code/HARDWARE/TRACK/track.c#L52)
- **助手补充**　仅有一路读低的五种组合会更新偏差。若复位后第一轮就是全白，初值为 0，写入 1500。已经检测过黑线再丢线时，目标值由上一次有效结果决定。初次全白和多探头同时为低的场景本轮未单独作答。
- **构建**　12 月 25 日 21:47 的配套工程 Keil 日志显示 0 错误、0 警告，耗时 00:00:00。该次日志没有源文件重新编译或链接的条目，仅据此记下增量构建状态。
- **软件测试及仿真**　本人完成口头代码推演，独立运行的软件测试或仿真结果暂无记录。
- **实板**　上述数字来自源码推演。本轮未收到新烧录、传感器读数、舵机实测或小车循迹反馈。首轮记录见 [Day09](../Day09_Infrared_Tracking_Servo_Control/README.md)。

下次从第一章[《九、超声波测距&定时器计时》](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcnSLBRtMLCB2wiWcMuViOoyg)标题起。

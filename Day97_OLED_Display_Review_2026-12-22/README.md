# Day97｜第一章复学 · OLED 显示与 SDA 引脚调整

学习日期为 2026 年 12 月 22 日。复学范围为第一章第七节《OLED 显示》。本次读完显示接口与格式化字符串，用配套工程把 OLED 的 SDA 从 PA7 改为 PA5，完成 Keil 编译。

## 读图与代码

- 从 K1、K2 的显示效果和接线表开始，读了 `oled.c`、`oled.h`、`oledfont.h` 的分工及 ASCII 字模。K2 分支先调 `OLED_Clear()`，再按坐标和字号显示字符串。[本节起点](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcnzWg0TJvBFavxLZfaDEXqog) · [K2 代码图](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcnnbdINAPoFA3vEXhlBG2oRh)
- **独立答对**　屏幕高度 64 像素，用 16 像素高的字连续排四行时，`y` 的起点为 `0、2、4、6`。在本例驱动里，`y` 每增加 1 对应向下 8 像素。例程还把 8 像素高的两行文字分别放在 `y = 2`、`y = 3`。
- **独立答对**　K1 分支的 `sprintf(text, "you have %d yuan!", your_money)` 把数字格式化到 `text`，`OLED_ShowString(8, 2, (u8 *)text, 8)` 再把这句话显示到屏幕上。[K1 代码图](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcnKIi7wnG2VTJmPTCTBJusId) · [配套主函数](Code/USER/main.c#L26)
- **经讲解后复述**　`(u8 *)text` 转换的是首地址的指针类型。函数参数里的 `unsigned char ch[]` 按指针参数处理。`ch + j` 算出地址，`ch[j]` 等价于 `*(ch + j)`，每次读出一个 `u8` 值。读到值为 0 的结束符时停止。本人从最初的“先解引用再转整个数组”理解，纠正到能写出这段说明的评论措辞。[手册中的说明](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcnz6yCP1XbqxwFTzFiiNwcqp) · [函数声明](Code/HARDWARE/OLED/oled.h#L45) · [实际读取循环](Code/HARDWARE/OLED/oled.c#L184)

手册版本 90479 的正文用于本轮阅读。收尾时以 90480 再核对指针说明和接续标题。最后学习停在 `OLED_ShowString()` 的指针实参与字符串结束符，节末总结框可作书签。[本节结尾](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#OPsFdJM9XoGTKlxaqlIch3Kdnag)

## SDA 从 PA7 改为 PA5

本人先写出两处对应的更改，再在 Keil 工程中保存：

| 位置 | 已保存的代码 |
| --- | --- |
| `oled.c` 的 `OLED_Init()` | 先给 GPIOA 开时钟，再把 `GPIO_Pin_5 \| GPIO_Pin_6` 配成推挽输出。 |
| `oled.h` 的两条 `OLED_SDIN` 宏 | 拉高、拉低 SDA 都访问 `GPIOA, GPIO_Pin_5`，两条 SCL 宏仍使用 PA6。 |

[Keil 工程入口](Code/USER/LED.uvprojx) · [GPIO 初始化](Code/HARDWARE/OLED/oled.c#L225) · [SDA/SCL 宏](Code/HARDWARE/OLED/oled.h#L29)

| 证据 | 结论 |
| --- | --- |
| 静态核对 | K1/K2 显示代码沿用配套例程，SDA 的初始化和两个输出宏均已对应 PA5。核对 17 个 Keil 文件引用及 9 个头文件搜索目录，完整源码随档保存。 |
| 编译 | 12 月 22 日 13:27 的原工程 Keil 增量构建重新编译 `main.c`、`oled.c`，0 错误、0 警告并生成 HEX。归档副本全量编译暂无记录。 |
| 软件测试 | 本轮没有独立仿真、自动化测试或运行输出记录。 |
| 硬件实测 | 本人确认此前已经做过 OLED 实验，本轮决定不重复上板。Day08 的文字显示和动画实板结果采用 PA6/PA7。PA5 版本本轮验证到编译通过。 |

[Day08 历史实板记录](../Day08_OLED_YueXinCat_Animation/README.md)

下次从第一章[《八、循迹小车之红外寻迹传感器》](https://my.feishu.cn/wiki/F1XQwrahqiF2ttknUyecU7qpnre#doxcnDFkf9PmLfLGMgGPhdiFm6g)标题开始。第三节《如何自己添加代码文件》和第六节《仿真&实物debug》整节复学留待补上。

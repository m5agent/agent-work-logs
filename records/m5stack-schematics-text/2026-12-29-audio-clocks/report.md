# K125 的 PDM 引脚与 A149 的时钟来源

## AtomS3U

对照 K125 v1.0 图纸 70e612bfcb0f11e30545c224da41f1915fd9de738662164330480c582bcf41ef 的 U2，三语产品页与 [M5Unified 选脚](https://github.com/m5stack/M5Unified/blob/9aac9ffe76ad186583d9a155dc45bb98e551976c/src/M5Unified.inl#L2325-L2331)。虚拟机从原文件取出这个分支，使用相同 GPIO 枚举值与两个初值为负一的字段运行。关闭内部麦克风保持初值，打开时数据为 38，时钟为 39。第一次生成缺少下载清单，通过标准下载脚本取回并核对原图。

## Atomic Voice Base

核对 A149 图纸 cf413df4fc1aa5231cafcbd077555a559e3626c4b3618a3a10aff9be41ac5345 的 J1、J2 和 U2。[原驱动](https://github.com/m5stack/M5Atomic-EchoBase/tree/0d4e074127903d5d2b2a466c7d766584c32f7da8) 初始化和分频代码使用模拟 I2C 寄存器，16、32 和 48 kHz 依次执行。默认从位时钟取时，REG01 均为 0xBF。独立主时钟输入的对照为 0x3F。Chrome 与 Linux 访客核对三语修订。

## 回放

[执行记录](evidence/audio.json)含源文件摘要和输入。将两份生成文档分别装入内存 SQLite，逐个检查各项词组能否同时出现在一条证据内。K125 从 1/4 到 4/4，A149 从 1/3 到 3/3。旧的数据与时钟对应项、功放对照项均保留。两分支独立运行及十三项修订本地合并后运行 unittest discover，各通过 22 项。未更新索引，未验证音频输入、输出或实际电气。

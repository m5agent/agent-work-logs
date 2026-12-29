# 两个称重固件在平均滤波长度为 2 时除零

## 复现

从 [U177](https://github.com/m5stack/M5Unit-Miniscale-Internal-FW/blob/683ce3ed15f67c41714eeb7c38083bbd75a94729/miniscale-code/miniscale/Core/Src/main.c#L154) 和 [U180](https://github.com/m5stack/M5Unit-Miniscale-Internal-FW/blob/683ce3ed15f67c41714eeb7c38083bbd75a94729/weight-i2c-code/weight-i2c/Core/Src/main.c#L156) 分别提取原 avg_filter、寄存器写入和采样分支。[驱动](https://github.com/m5stack/M5Unit-Miniscale/blob/d63cdf6aec51c07b39c0924bf0bf023223b9aa70/src/UNIT_SCALES.cpp#L75) 通过受控传输把 2 写入寄存器 0x81。每次从默认 10 开始，写入等级 n 后顺序输入 1 到 n，等级 0 时输入 7。

[回放](evidence/cases.json)显示两份实现均在剔除极值后以 len 减 2 为除数。等级 2 产生 NaN。加入 -fsanitize=float-divide-by-zero -fno-sanitize-recover=all 后两份都报告除零。等级 0、1、3、10 和 50 分别返回 7、1、2、5.5 和 25.5。等级 1 仅确认该输入有限，是否符合预期需单独定义。

未运行完整固件或称重传感器。数值为虚拟机内原算法的输出，未推断实物、显示或持久化行为。

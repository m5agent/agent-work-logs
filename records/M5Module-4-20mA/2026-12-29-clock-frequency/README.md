# M5Module-4-20mA 的 I²C 时钟参数

2026-12-29 · code_change · **PASS** · virtual-device validation

将驱动私有成员的宽度从 8 位改为 32 位。默认值 100000 传给 TwoWire::begin 时，原版收到 160，修订版收到 100000。七项回归从两项通过变为全部通过。

[复现与范围](report.md) · [运行清单](run.json) · [前后输出](evidence/evidence.txt)

仅验证驱动向记录桩传递的整数。未测量实物总线的 SCL 频率。

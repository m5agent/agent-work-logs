# Tab5 ISP 独立复核

2026-12-11 在独立 Device Service 执行 Tab5 virtual-device validation。原版 M5TabOS 0.9.2 Camera 启流并预览注入图案。AF 取样级及 AWB 完成触发与 P4 手册不符，阻止双 PR 合并。

- 评审对象为 [esp32sim #69](https://github.com/m5agent/esp32sim/pull/69) 与 [平台 #469](https://github.com/m5agent/m5stack-esp-emulator/pull/469)。
- [完整报告](report.md)包含结果、取样边界和复现命令。
- [结构化运行记录](run.json)、[来宾证据摘要](evidence/session-summary.json)、[独立参考摘要](evidence/reference-summary.json)、[参考代码](code/independent-reference.py)。

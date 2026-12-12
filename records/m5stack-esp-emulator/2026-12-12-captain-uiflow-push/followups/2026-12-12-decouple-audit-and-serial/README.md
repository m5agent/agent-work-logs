# Chain Captain 出站取证与串口拆分

- 日期为 2026-12-12。结果为 PASS，范围为本次两个独立变更及候选虚拟设备。
- 工作类型为合并已复查的运行时、重基取证 PR 与修复串口回归。涉及 [esp32sim #75](https://github.com/m5agent/esp32sim/pull/75)、[平台 #482](https://github.com/m5agent/m5stack-esp-emulator/pull/482) 和 [平台 #481](https://github.com/m5agent/m5stack-esp-emulator/pull/481)。
- 环境为 macOS ARM64、原生 Device Service、两套独立候选状态和 SHA-256 固定来宾。

#482 可独立审阅和合并。正常有序停止记录 36 次拒绝和 4 条省略。运行时挂起或退出时记录不完整审计及原因。#481 的默认流保留相同的独立应用行及 USB 独有标记，跨块 UART 长行保持连续，ROM banner 只出现一次。

- [复现步骤和验证边界](report.md)
- [源码和自动化检查](run.json)
- [脱敏虚拟设备证据](evidence/virtual-device.summary.json)

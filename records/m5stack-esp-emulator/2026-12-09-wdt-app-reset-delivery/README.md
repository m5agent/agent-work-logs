# esp32sim APP 看门狗复位投递复验

- 日期 `2026-12-09`
- 结果 `PASS`，virtual-device validation
- 工作类型 `code_change`
- 评审 [esp32sim #50](https://github.com/m5agent/esp32sim/pull/50)、[平台 #443](https://github.com/m5agent/m5stack-esp-emulator/pull/443)
- 源码版本 `8fb846c93105a47a3ab8e0ae12ec9fc96de0e40f`，平台 `d4e2951c886f0a2e9547e939e2c957716095877b`
- 环境 Apple arm64、固定 ESP-IDF v5.5.5 工具链和隔离 Device Service

相同 Core2 固件在旧运行时读到 `0x0b` 但 APP 启动计数仍为 0。修复后 APP
执行 ROM 启动地址，计数变为 1，PRO 继续原应用。Core2 和 CoreS3 在新运行时各通过 14 次热复位。
[完整报告](report.md) · [样本与哈希](evidence/replay-summary.json) · [执行索引](run.json)

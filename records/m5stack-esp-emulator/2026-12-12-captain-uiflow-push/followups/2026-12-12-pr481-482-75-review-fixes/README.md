# Chain Captain 串口与 TCP 审计复审修复

- 日期为 2026-12-12，结果为 PASS，范围为独立复审的两个 P2。
- 工作类型为代码修复与 virtual-device validation。涉及 [平台 #481](https://github.com/m5agent/m5stack-esp-emulator/pull/481)、[平台 #482](https://github.com/m5agent/m5stack-esp-emulator/pull/482) 和 [esp32sim #75](https://github.com/m5agent/esp32sim/pull/75)。
- 环境为 macOS ARM64、隔离 Device Service、原版固件与独立 ESP-IDF 夹具。精确源码、二进制和镜像摘要记录于 [run.json](run.json)。

默认串口保留 USB 独有的应用标记，启动 banner 仍只出现一次。快速导出和直接停机分别取得 36 次拒绝、4 条省略明细及完整的 32 条样本。原版 Chain Captain Access Code 和 MQTT、CoreS3 USB CDC 与 NanoC6 R1 复验均通过。物理硬件、浏览器来宾、真实云端下载和独立 P4 停机取证为 NOT RUN。

- [复现与结果](report.md)
- [校验和验收摘要](run.json)
- [脱敏来宾及证据结果](evidence/virtual-device.summary.json)

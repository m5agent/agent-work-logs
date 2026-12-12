# Chain Captain TCP 出站决策取证

- 日期为 2026-12-12，结论为 **PARTIAL**，新增出站 TCP 取证通过 virtual-device validation。
- 工作类型为代码变更与复验，由 [平台 PR #482](https://github.com/m5agent/m5stack-esp-emulator/pull/482) 和 [运行时 PR #75](https://github.com/m5agent/esp32sim/pull/75) 交付，承接 [平台 PR #481](https://github.com/m5agent/m5stack-esp-emulator/pull/481)。
- 最终平台为 `68f4e46cfce36f4fd378ffc291261cb45d6cb358`，运行时为 `ee86c2d98a8afb1412ff0c2ca55642b6f4b875d4`。环境为 macOS ARM64、原版 Chain Captain UIFlow2 v2.5.5、隔离原生 Device Service 和本地 MQTT 对端。
- 原版与候选默认策略均产生九次 TCP 重置。候选通过会话事件和证据 ZIP 给出目的类型与拒绝原因。真实配对启动显示 Access Code，临时授权的合成下发绘出纯绿帧。
- 云端实际提供的代码与资源下载端点仍待真实下发取证。

- [报告和复现步骤](report.md)
- [运行摘要](run.json)
- [脱敏事件摘要](evidence/virtual-device.summary.json)

默认为配对端口授权及可执行 Flash 测量。证据覆盖 TCP 策略判定和合成下发，实际云端代码下载、浏览器来宾与物理硬件为 NOT RUN。

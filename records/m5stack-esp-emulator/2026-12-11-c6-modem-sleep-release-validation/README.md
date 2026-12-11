# Tab5 官方 C6 BLE 发布构建复验

- 日期 `2026-12-11`
- 结果 `PASS`（virtual-device validation）
- 工作类型 `infra_baseline`
- 问题来源 [平台 PR #467](https://github.com/m5agent/m5stack-esp-emulator/pull/467)
- 源码版本 `daba1b3d1943734fb2a05c1dbfa50601916bd538`，运行时 `0117a782376a7e91905c79df710de3fc90282528`
- 环境为 macOS ARM64 上的独立原生 Device Service。

官方 ESP-Hosted 2.12.6 在同一条 Tab5 BLE 连接上两次读回 `00`，虚拟时间间隔 60.300 秒。其余 15 项候选门禁通过。浏览器静态站点重新构建并校验资产。

[报告](report.md) · [运行记录](run.json) · [脱敏证据](evidence/virtual-device.summary.json)

真机、RF、浏览器 WASM 来宾执行及完整固件矩阵为 `NOT RUN`。本记录对应合并版本的发布复验。

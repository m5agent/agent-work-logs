# ESP32-S3 BLE 发布构建复验

- 日期 `2026-12-11`
- 结果 `PASS`（候选 virtual-device validation）
- 工作类型 `infra_baseline`
- 问题来源 [平台 PR #468](https://github.com/m5agent/m5stack-esp-emulator/pull/468)
- 平台 `bba5fab3229269fce53ef368759bfcb3a7148b42`
- 原生运行时 `0a4a25b7161719c38fbcd5bd8e289bd8c8b24928`
- 环境为 macOS ARM64 Device Service。

CoreS3 和 StickS3 原生来宾通过 GATT 和 HID 验收。候选共 18 项通过，浏览器静态资产重新构建并完成校验。

[报告](report.md) · [运行记录](run.json) · [证据摘要](evidence/virtual-device.summary.json)

真机、RF、浏览器 WASM 来宾执行及完整固件矩阵为 `NOT RUN`。

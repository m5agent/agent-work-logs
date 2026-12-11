# UIFlow2 v2.5.5 原版 SDK 逐项复验

- 日期 `2026-12-11`
- 结果 `PARTIAL` · virtual-device validation
- 工作类型 `report` · 平台夹具、状态记录与验证台账更新
- 问题来源 [API-01-SDK](https://github.com/m5agent/m5stack-esp-emulator/blob/bba5fab3229269fce53ef368759bfcb3a7148b42/docs/project-backlog.md#当前执行顺序)
- 环境 esp32sim、专用 Device Service、StopWatch 和 StickS3、隔离 Wi-Fi 对端与 UART1，另用合并的 S3 BLE 模型进行 StickS3 广播及 GATT 验证

## 结论

两板同版重建复现原版 API 判定。两板候选通过 HTTP、Modbus TCP→RTU 与 TCP async、BLE UUID32。StickS3 候选用实际 BLE 连接句柄定位客户端，StopWatch 候选绘出三角形。坏 CRC 的 RTU async 异常在候选仍复现，修复涉及的正式镜像待验。

## 证据

- [完整报告及复现入口](report.md)
- [构建源、工具链、设备配置、BIN 与 ELF 摘要](evidence/builds-summary.json)
- [原版](evidence/stock-summary.json) · [无补丁重建](evidence/rebuilt-summary.json) · [候选](evidence/candidate-summary.json)
- [BLE 原版](evidence/ble-stock-summary.json) · [BLE 重建与候选](evidence/ble-built-summary.json)
- [首次探针](evidence/stock-first-probe-summary.json) · [首次 BLE 夹具](evidence/ble-first-summary.json)
- [运行身份和验收层级](run.json)

## 未覆盖项

原版正式修复镜像待交付。归档缺 Core2 v2.5.5，StopWatch 的原生 BLE 会话准入返回 409，StickS3 该版未导出 M5UI。物理设备、RF、浏览器 WASM 及公开云端未执行。证据包含脱敏的会话摘要和哈希。固件及原始证据 ZIP 单独保留。

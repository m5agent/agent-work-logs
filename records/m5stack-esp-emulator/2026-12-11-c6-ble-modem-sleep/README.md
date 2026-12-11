# ESP32-C6 BLE modem sleep 时序

- 日期：`2026-12-11`
- 结果：`PASS`（virtual-device validation）
- 工作类型：`code_change`
- 问题来源：[Tab5 ESP-Hosted BLE 独立复核](https://github.com/m5agent/agent-work-logs/blob/c603c445524bea7a97d748c2f01c37bef26c6f42/records/m5stack-esp-emulator/2026-12-11-tab5-hosted-ble/independent-review.md)
- 源码版本：[esp32sim 7ce3034a](https://github.com/m5agent/esp32sim/commit/7ce3034a48c4a5b9237101fe6269338cbd218398)
- 环境：macOS arm64，独立原生 Device Service，Tab5 P4 经 SDIO 驱动 C6，NanoC6 用单芯片模式
- 交付：[运行时 PR #67](https://github.com/m5agent/esp32sim/pull/67) · [平台 PR #467](https://github.com/m5agent/m5stack-esp-emulator/pull/467)

## 结论

官方 ESP-Hosted 2.12.6 启用 BLE modem sleep，在同一连接上两次读回
GATT `00`，间隔 60.300 秒来宾时间。修复后平台默认 BLE 会话使用官方
镜像，并在会话及证据中明示来源与 modem sleep 状态。

## 关键证据

- 基线 67 次收窗错过且未读回 GATT。候选 6 次错过，连接继续传输。
- 27–29 ms 和 55–65 ms 两组休眠的 MAC 时间锚点提前量中位数均为 328 µs。
- [会话、固件、运行时、清理及回归检查结果](evidence/modem-sleep-summary.json)

## 文件

- [完整报告](report.md)
- [独立复核与合并记录](independent-review.md)
- [结构化记录](run.json)
- 补丁见源码提交，复现命令见完整报告。

## 未覆盖项

C6 专用 ESP-IDF light/deep sleep 夹具、98TAB5 HID 配对与输入、M5TabOS
和 UIFlow2 的 BLE 操作、浏览器 Tab5 Hosted BLE、实体硬件、RF、电流与现场部署。

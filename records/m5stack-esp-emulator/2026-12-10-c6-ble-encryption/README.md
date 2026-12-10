# NanoC6 BLE 链路加密与 ATT

- 日期 `2026-12-10`
- 结果 `PASS`（NanoC6 原生虚拟设备功能），`PARTIAL`（RUNTIME-11 总体）
- 工作类型 `code_change`
- 问题来源 [RUNTIME-11 / #415](https://github.com/m5agent/m5stack-esp-emulator/issues/415)
- 源码版本 [esp32sim `922b50e0`](https://github.com/m5agent/esp32sim/commit/922b50e0df2d149fd010e7c66aa5c53f8a50d205) · [平台 `b3bd5125`](https://github.com/m5agent/m5stack-esp-emulator/commit/b3bd5125f83e8564573392d1292cf4434dd45a80)
- 环境 ESP-IDF v5.5.5 及 NanoC6 ROM 启动，Device Service 原生 `esp32sim` 会话

匹配的测试 LTK 完成双向加密握手和 ATT Read，返回 `Hello World says Neil`。
错 LTK 在第一帧加密响应触发 MIC 失败，来宾以 `0x3D` 断开并重新广播。
同一固件的明文 GATT 回归通过。

- [实施与复验报告](report.md)
- [结构化执行记录](run.json)
- [Node 20 平台全量复跑](followups/2026-12-10-platform-node20/README.md)
- [会话证据摘要](evidence/session-summary.json)
- [可复现的固件与会话用例](https://github.com/m5agent/m5stack-esp-emulator/blob/b3bd5125f83e8564573392d1292cf4434dd45a80/tests/firmware/nanoc6_ble_link/README.md)

BT_BB、BT_BB_NMI、BLE_TIMER、BLE_SEC 的独立来宾事件及完整基带/PHY 仍待验。
真机、物理 RF、浏览器 WASM、SMP 配对和加密暂停均为 `NOT RUN`。

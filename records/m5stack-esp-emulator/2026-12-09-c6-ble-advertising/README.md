# NanoC6 原控制器 BLE 广播

- 日期 `2026-12-09`
- 工作类型 `code_change`
- 结果 `PASS`（NanoC6 原生 CLI 被动广播）。`RUNTIME-11` 仍为 `PARTIAL`
- 环境 esp32sim 本地原生 CLI、C6 mask ROM、NanoC6 与 Unit C6L 虚拟设备
- 问题来源 [#415](https://github.com/m5agent/m5stack-esp-emulator/issues/415)
- 源码版本 `m5agent/esp32sim@3809a2ab396f490802ec4d58b4bb7ba3ea4cb265`、`m5agent/m5stack-esp-emulator@cfc06366ea84f98cdd6dde993fc415b40a54b954`

NanoC6 使用可重建的 ESP-IDF v5.5.5 应用，在 2 秒来宾时间内保持单次启动。
串口出现原控制器 commit 与 `advertiser: STARTED`。接收端在信道 37 / 38 / 39
分别收到 19 / 19 / 19 个有效 PDU，BT MAC 单源中断 57 次。
MeshCore v1.19.0 Unit C6L 的单独结果为 `PASS`。

[复现和验证边界](report.md) · [结构化记录](run.json) · [固件和对端证据摘要](evidence/summary.json)

[独立评审、最终 runtime pin 与合并结果](independent-review.md)

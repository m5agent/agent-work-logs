# Tab5 ESP-Hosted BLE

- 日期 `2026-12-11`
- 结果 `PARTIAL`。P4 NimBLE 广播、连接、读 GATT 和默认 Wi-Fi 通过，98TAB5 初始化并开始扫描。
- 工作类型 `code_change`
- 源码版本 `m5agent/m5stack-esp-emulator@554083263570685a65b03fa9557877127442205f` 和 `m5agent/esp32sim@dce1af8609f2f9fd0101363146d7c5ab014a4dee`
- 环境 virtual-device validation，独立原生 Device Service，Tab5 P4 和 C6 SDIO 从机

98TAB5 的官方 1.4.1 从机返回 HCI Reset 和 LE Scan Enable 成功应答。
2.12.6 的固定构建关闭 BLE modem sleep，虚拟中央设备按 UUID 读回 `00`。
默认 UIFlow2 v2.5.5 保持 `cloud_egress=granted`，收到 MQTT CONNACK `20020005`。

- [完整报告](report.md)
- [结构化执行记录](run.json)
- [会话和镜像摘要](evidence/summary.json)
- [独立复核与对照](independent-review.md)

BLE HID 键鼠配对与事件、M5TabOS 和 UIFlow2 蓝牙、浏览器 BLE 和实体硬件为 NOT RUN。

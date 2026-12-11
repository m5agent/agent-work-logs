# Tab5 BLE / P4 合并版本验收

- 日期 `2026-12-11`
- 结果 `PASS`，15 项候选检查
- 工作类型 `hardware_test`，virtual-device validation
- 对象 `m5agent/m5stack-esp-emulator @ fa8b7b563f7ff2bf27f0b42907acf8cbfd3a2b60`
- 环境 macOS arm64，独立原生 Device Service，esp32sim `8ddc8860e7532a93eb1564809084cd59e281ca47`

Tab5 来宾完成 ESP-Hosted BLE 连接和 GATT 读回 `00`。CSI 两个图案各完成三帧，首个图案 CRC32 为 `6ef5091c`。USB MSC 返回写保护状态 `07/27/00`，并读回未变化的扇区。CoreS3、NanoC6 和 Tab5 的官方 UIFlow2 均获准访问 MQTT 并收到 `20020005`。

[报告](report.md) · [运行记录](run.json) · [脱敏逐案证据](evidence/virtual-device.summary.json)

实体设备、RF、BLE HID、浏览器来宾执行和全量固件矩阵为 `NOT RUN`。

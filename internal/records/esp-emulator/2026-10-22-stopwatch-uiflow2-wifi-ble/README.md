# StopWatch UIFlow2 同实例 WiFi/BLE 验证

- 日期：`2026-10-22`
- 结果：`PASS`（同实例 WiFi+BLE 5/5；真机 `NOT RUN`）
- 工作类型：`code_change`
- 源码版本：`m5agent/m5stack-esp-emulator @ f89bdf0`；
  UIFlow2 `release/2.5.3 @ db526ecc`
- 环境：macOS Apple Silicon；`esp-emu 0.50.0`；ESP32-S3；无真机

## 结论

StopWatch 同一 `esp-emu` guest 实例完成 WiFi 关联、DHCP、BLE
`BLEUARTServer`、外部 Bumble NUS GATT 写入和 guest 接收，5/5 PASS。

原厂镜像关闭 UART REPL，UART0 的 `i2c.master` 是非致命日志。用同源 UIFlow2
源码仅开启 UART REPL 后，probe marker 可见并完成网络检查。

## 关键证据

- 测试基础固件：
  `aa554a37e920e5efdbb8f3bdf6c9c84f149f9487670d4b321ba5cdb1223f3d23`
- WiFi+BLE probe 镜像：
  `c2dbf3425f06810ef6c38d979a1a54c531d7bf0b2f6f993aca92613a169a204f`
- 完整匹配 ELF：
  `587598bafef8d1308d4a29c3380074c3e60a81e2a425b7142d5fe6c4c2a48a15`
- Device Service session：
  `c41a36a1c98c4973ba526eaddfc7dc76`
- 5 项网络检查全部 `true`

## 文件

- `report.md`：实现、证据和边界
- `run.json`：结构化记录
- `evidence/stopwatch-wifi-ble-summary.json`：直接 runner 证据
- `evidence/device-service-session.json`：服务复现
- `evidence/test-results.txt`：构建和测试结果
- `patches/0001-stopwatch-uart-repl-test.patch`：测试可观测性构建修改

## 未覆盖项

- 原厂业务应用网络行为：`NOT RUN`；
- 真实 WiFi/BLE 射频与天线：`NOT RUN`；
- 真机：`NOT RUN`；
- 其他 S3 设备的同类验证：`NOT RUN`。

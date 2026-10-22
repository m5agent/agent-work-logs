# AtomS3R UIFlow2 同实例 WiFi/BLE 验证

- 日期：`2026-10-22`
- 结果：`PASS`（同实例 WiFi+BLE 5/5；真机 `NOT RUN`）
- 工作类型：`code_change`
- 源码版本：`m5agent/m5stack-esp-emulator @ 0bf06a6`；
  UIFlow2 `release/2.5.3 @ db526ecc`
- 环境：macOS Apple Silicon；`esp-emu 0.50.0`；ESP32-S3；无真机

## 结论

AtomS3R 同一 `esp-emu` guest 实例完成 WiFi 关联、DHCP、BLE
`BLEUARTServer`、外部 Bumble NUS GATT 写入和 guest 接收，5/5 PASS。

此前观察到 I2C/WebSocket 日志但缺少 probe marker，不能证明 radio 失败；
同源 UIFlow2 源码开启 UART REPL 后，网络检查完整通过。

## 关键证据

- 测试基础固件：
  `0fcd289602c89841e2b56d5c2eff86806525c3eac8d636052804307bf34f5388`
- WiFi+BLE probe 镜像：
  `aa5dcfc35c2a14082d19f8b12363e80f827122019c10ad0bc68f236650c92930`
- 完整匹配 ELF：
  `8695b676792508ff4a2c310a70410f138238a53330b4ec9a5a08900c84f9e90e`
- Device Service session：
  `a77907210b9b44d5946f4e127bd9125d`
- 5 项网络检查全部 `true`

## 文件

- `report.md`：实现、证据和边界
- `run.json`：结构化记录
- `evidence/atoms3r-wifi-ble-summary.json`：直接 runner 证据
- `evidence/device-service-session.json`：服务复现
- `evidence/test-results.txt`：构建和测试结果
- `patches/0001-atoms3r-uart-repl-test.patch`：测试构建修改

## 未覆盖项

- 原厂业务应用网络行为：`NOT RUN`；
- 真机 WiFi/BLE：`NOT RUN`。

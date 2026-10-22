# CoreS3 UIFlow2 同实例 WiFi/BLE 验证

- 日期：`2026-10-22`
- 结果：`PASS`（同实例 WiFi+BLE 5/5；真机 `NOT RUN`）
- 工作类型：`code_change`
- 问题来源：继续推进非 Tab5 热门设备的 WiFi/BLE 移植
- 源码版本：`m5agent/m5stack-esp-emulator @ 165f111`；
  UIFlow2 `release/2.5.3 @ db526ecc`
- 环境：macOS Apple Silicon；`esp-emu 0.50.0`；ESP32-S3；无真机

## 结论

CoreS3 已完成同一 `esp-emu` guest 实例中的 WiFi 关联、DHCP、BLE
`BLEUARTServer`、外部 Bumble NUS 连接/GATT 写入和 guest 接收，5/5 PASS。

之前把 UART0 的 `i2c.master` 日志归类为板级阻塞并不准确。原厂 UIFlow2
配置为 `MICROPY_HW_ENABLE_UART_REPL=0`；同源源码仅把该测试构建选项改为 1
后，probe marker 可见并完成全部网络检查。该日志是非致命的，不能据此判定
应用没有启动。

## 关键证据

- UIFlow2 测试基础固件：
  `14ff83cf0d35923110397132b9dbc2e658287a1a69253100ee7274acd629f89a`
- WiFi+BLE 测试镜像：
  `9443de1be81afdcb209abd6f7be80925e1d7c82d735ac231e8396649e838e5f6`
- 完整匹配 ELF：
  `7cd55913cadeb2d35e0f438d8a586b44a9154606a5fbebfe7c959a36f9ac438c`
- Device Service session：
  `24b9e032d5d846368bfb01c6a209c904`
- Service checks：
  `UIFLOW_WIFI_CONNECTED`、`UIFLOW_WIFI_RESULT: PASSED`、
  `UIFLOW_BLE_READY`、`ble_probe`、`ble_device_to_host` 全部 `true`

## 文件

- `report.md`：构建、纠正、验证和边界
- `run.json`：结构化记录
- `evidence/cores3-wifi-ble-summary.json`：直接 runner 证据
- `evidence/device-service-session.json`：Device Service 复现
- `evidence/test-results.txt`：构建和测试结果
- `patches/0001-cores3-uart-repl-test.patch`：仅用于测试可观测性的构建修改

## 未覆盖项

- 原厂业务应用网络行为：`NOT RUN`，probe 替换了用户脚本；
- 真实 WiFi/BLE 射频、天线和时序：`NOT RUN`；
- 真机：`NOT RUN`；
- AtomS3R、StopWatch 和其余 S3 设备的同类验证：`NOT RUN`。

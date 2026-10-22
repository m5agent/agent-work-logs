# ESP-Emulator ESP32-C6 UIFlow2 WiFi/BLE 数据面

- 日期：`2026-10-22`
- 结果：`PASS`（仅模拟器数据面）
- 工作类型：`code_change`
- 问题来源：用户要求从热门非 Tab5 设备开始推进 WiFi/BLE 移植，并接入 Device Service
- 源码版本：`m5agent/m5stack-esp-emulator @ 90b56ca`
- 环境：macOS Apple Silicon；`esp-emu 0.50.0`；UIFlow2 `v2.5.3`；ESP-IDF `v5.5.4`；无真机

## 结论

ESP32-C6 UIFlow2 的同实例 WiFi+BLE 链路已跑通：

- NanoC6 官方库存镜像完成 `network.WLAN` scan、关联和 DHCP；
- 同源 UIFlow2 NanoC6 4 MB 构建与 Nesso N1 16 MB 构建分别使用匹配 ELF，在同一
  `esp-emu` 实例中完成 WiFi、DHCP、`BLEUARTServer` 广播，以及外部 Bumble
  connect / GATT discover / subscribe / write；
- 两端都观察到 guest 侧 `LANE_BLE_RX b'M5_LANE'`；
- NanoC6 通过 Device Service `runtime=network` 会话复现相同 checks；
- 新增 `generic-observe --ble`、匹配 ELF 强制检查、设备级 console 配置和可验证的
  build provenance。

## 关键证据

- 平台测试：`111/111 PASS`
- `RUNTIME_COVERAGE_OK`
- `PERIPHERAL_CATALOG_OK`
- NanoC6 WiFi+BLE：5/5 checks PASS
- Nesso N1 WiFi+BLE：5/5 checks PASS
- Device Service：session `48e27f5fb7b44c69852b99993787fa78`，5/5 checks PASS
- 源码里程碑：`bb7a095`、`90b56ca`

## 文件

- `report.md`：根因、实现、执行和边界
- `run.json`：结构化记录
- `evidence/nanoc6-wifi-ble-summary.json`：NanoC6 数据面摘要
- `evidence/nesso-wifi-ble-summary.json`：Nesso N1 数据面摘要
- `evidence/device-service-session-summary.json`：服务会话摘要
- `evidence/console-diagnosis.md`：C6 UART0 静默的定位过程
- `evidence/test-results.txt`：自动化检查摘要

## 未覆盖项

- 真机 WiFi/BLE：`NOT RUN`；
- 未修改用户程序的原始 UIFlow2 业务应用：`NOT RUN`；
- QEMU 板级外设与 `esp-emu` 网络在单进程同时运行：`NOT RUN`；
- Bluedroid、Classic Bluetooth 和任意手机互操作：`NOT RUN`；
- Core2 classic ESP32 WiFi PHY/MAC 与 BT controller：仍为独立长周期工作。

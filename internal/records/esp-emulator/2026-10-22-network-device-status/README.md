# ESP-Emulator 设备级网络状态契约

- 日期：`2026-10-22`
- 结果：`PASS`（仿真控制面与能力声明；真机 `NOT RUN`）
- 工作类型：`code_change`
- 问题来源：用户要求从热门设备推进非 Tab5 WiFi/BLE 移植，并避免把部分验证写成全部可用
- 源码版本：`m5agent/m5stack-esp-emulator @ adfb4e0a96166da0c4d7e6b09ff174e3c7ad0003`
- 环境：macOS Apple Silicon；Device Service 本地租约服务；`esp-emu 0.50.0`；无真机

## 结论

Device Service 现在显式返回每台设备的 `network_status`。只有具有设备级
WiFi/BLE 证据的 StickS3、NanoC6 和 Nesso N1 标记为 `validated`；
CoreS3、AtomS3R 和 StopWatch 的官方 UIFlow2 启动仍受板级初始化阻塞，标记为
`board-init-blocked`；Core2 与 Tab5 标记为 `not-supported`。这项改动收紧了
公开声明的语义，但仍不构成真机验证。

## 关键证据

- 平台 Python 测试：`113/113 PASS`
- `runtime_coverage.py --check`：`RUNTIME_COVERAGE_OK`
- `peripheral_catalog.py --check`：`PERIPHERAL_CATALOG_OK`
- OpenAPI YAML 解析：`OPENAPI_YAML_OK`
- 重启后的 Device API 返回：
  - `network_enabled=true`
  - StickS3/NanoC6/Nesso N1：`validated` 且 `features.network=true`
  - CoreS3/AtomS3R/StopWatch：`board-init-blocked` 且
    `features.network=false`
  - Core2/Tab5：`not-supported` 且 `features.network=false`

## 文件

- `report.md`：改动、验证和边界
- `run.json`：结构化记录
- `evidence/device-catalog-summary.json`：运行中服务的设备能力摘要
- `evidence/test-results.txt`：执行检查结果

## 未覆盖项

- CoreS3、AtomS3R、StopWatch 和其余 S3 设备的官方 UIFlow2 同实例网络运行：
  `NOT RUN`；
- Core2 stock WiFi/BLE：`NOT RUN`，仍缺少经典 ESP32 WiFi MAC/PHY 与
  Bluetooth controller；
- Tab5：按用户要求暂不推进；
- 真机 WiFi/BLE：`NOT RUN`。

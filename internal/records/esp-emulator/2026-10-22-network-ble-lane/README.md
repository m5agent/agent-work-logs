# ESP Emulator StickS3 WiFi/BLE lane

- 日期：`2026-10-22`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：内部产品路线讨论
- 源码版本：`m5agent/m5stack-esp-emulator @ 8425bb1`
- 环境：`esp-emu 0.50.0`、ESP-IDF `v5.5.5`、UIFlow2 `v2.5.3`、Bumble `0.0.236`

## 结论

新增了可复用的 WiFi/TCP 与 BLE 模拟测试 lane。StickS3 的 ESP-IDF HTTP
路径完成 WiFi 关联、user-mode DHCP、受控 HTTP/TCP 请求和 1 MiB 完整下载；
UIFlow2 路径完成真实 `network.WLAN` 扫描/关联/DHCP 和
`BLEUARTServer` 的 Bumble 扫描、连接、NUS GATT 发现、订阅及写入回调。

Burner 公开数据显示，StickS3 是当前模拟设备中非 Tab5 固件记录数最高的型号
（181 条，对比 Core2 97、CoreS3 61），因此作为首个热门设备。

整体状态为 `PARTIAL`：WiFi/TCP 与 BLE 在独立 lane 均 PASS；同一 UIFlow2
实例中 BLE GATT 连接后 WiFi 未继续推进；真机验证和 Device Service 接入
均未运行。

后续更正（`bb0c5b3`）：同实例问题定位为 UIFlow2 WebREPL 抢走批量 REPL
输入，不是 WiFi/BLE 共存失败。采用分阶段唯一 marker 注入后，同一 UIFlow2
实例已经同时完成 BLE GATT 与 WiFi DHCP，Device Service session
`55f7c613430545a389c32c355787a9cd` 为 PASS。

## 关键证据

- 平台单测：`89/89 PASS`
- runtime coverage：`RUNTIME_COVERAGE_OK`
- peripheral catalog：`PERIPHERAL_CATALOG_OK`
- ESP-IDF HTTP：1 MiB `complete=1`，`HTTP_TPUT_RESULT: PASSED`
- UIFlow2 BLE：外部 Bumble 完成扫描、连接、NUS GATT、订阅、写入
- ESP-IDF smoke：WiFi/DHCP、NimBLE advertising、`failed=0`
- 公开 StickS3 UIFlow2 v2.5.3 镜像：HTTP 200、8,384,512 bytes、有效 ESP32-S3 镜像

## 文件

- `report.md`：实现、执行和边界
- `run.json`：结构化结果
- `evidence/summary.json`：哈希与检查摘要
- `evidence/http-serial-summary.txt`：脱敏 HTTP 日志
- `evidence/ble-section-summary.txt`：脱敏 BLE 两侧标记
- `evidence/smoke-summary.txt`：脱敏 smoke 标记

## 未覆盖项

- 实机 WiFi/BLE：`NOT RUN`
- 同一实例 WiFi+BLE：已由后续 `bb0c5b3` 修正为 PASS
- 外部互联网、DNS 公网解析、TLS、云端服务：`NOT RUN`
- Bluedroid/Classic Bluetooth：`NOT RUN`
- Core2 ESP32 LX6 网络：`NOT RUN`，需要独立 PHY/网络路径
- Device Service 的网络会话与能力开关：`NOT RUN`

# StickS3 深圳天气、公网与按键联动

- 日期：`2026-10-23`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户要求验证 StickS3 刚提交的 WiFi/BLE 模拟是否真实可用，并在公网可达时部署深圳实时天气和按键交互
- 源码版本：`m5agent/m5stack-esp-emulator @ 6ca9f83d941a88d2e777c9aa6d188abb9f1ce950`，天气应用与 StickS3 Wi-Fi-only lane 为当前工作树改动
- 环境：macOS Apple Silicon；QEMU 9.2.2；UIFlow2 v2.5.3；Bumble；无真机

## 结论

在重建正确的 StickS3 unified UIFlow2 镜像后，同一 QEMU guest 同时完成
WiFi/DHCP、公网 DNS/TCP/HTTP、受控 HTTP、BLE NUS 双向交换、135x240
天气页面和 A/B 按键响应。Open-Meteo 返回 HTTP 200，深圳当前温度
`27.3 C`、湿度 `50%`、天气代码 `0`；A 键触发刷新并改变画面，B 键把
单位切换到华氏并显示 `81 F`。

这是 simulation-only `PASS`。BLE 是 UART HCI offload 到 Bumble，WiFi
使用固定开放虚拟 AP；真机、原生 ESP32-S3 射频、WPA2/WPA3、RF 性能和
安全行为均未验证。

## 关键证据

- 最终 unified session：`f01f8023f7234fa190c092172762fc76`
- 最终天气镜像 SHA256：
  `48be33b4a5a399c83a896ebd9ce95edb8266a0651032d2c4afd4d998566bf1d2`
- 最终镜像大小：`8388608` bytes
- `/network`：`PASS`，WiFi、公网、受控 HTTP、BLE peer 共 `14/14` 检查通过
- 公网天气：Open-Meteo HTTP `200`，响应 `782-783` bytes
- 按键：`WEATHER_BUTTON_A 1`、`WEATHER_BUTTON_B 1 F`
- 帧 SHA256：
  - 按键前：`45a9956a5d76d73309981bc358aca9f616da88853f5e4999bb60cbbfda96871b`
  - A 键后：`72b8b594b019124609f12199d7275bbb7b9706ca8a439ab9c65f14f4ab1613b8`
  - B 键后：`ef29ca144ec356757b2e8acc5b963a6068cb59204c2aab793e72d10108fde3ca`
- 平台单测：`137/137 PASS`
- runtime coverage：`RUNTIME_COVERAGE_OK`
- peripheral catalog：`PERIPHERAL_CATALOG_OK`

## 文件

- `report.md`：复现、根因、改动、验证层级和边界
- `run.json`：结构化记录
- `code/sticks3_public_network/`：深圳天气与 A/B 按键应用
- `evidence/network-summary.json`：网络/BLE 检查摘要
- `evidence/device-state-summary.json`：电源与 IMU QOM 摘要
- `evidence/serial-summary.txt`：脱敏串口关键标记
- `evidence/ble-peer-summary.txt`：脱敏 BLE peer 流程
- `evidence/weather-*.png`：按键前后原始 framebuffer
- `evidence/build-and-test-summary.txt`：构建与回归结果

## 未覆盖项

- 实体 StickS3：`NOT RUN`；
- 原生 ESP32-S3 WiFi PHY / Bluetooth controller：`NOT RUN`；
- WPA2/WPA3、错误密码、重连、RF 距离/吞吐/安全：`NOT RUN`；
- 长时间运行、断网恢复、API 限流和生产天气服务 SLA：`NOT RUN`。

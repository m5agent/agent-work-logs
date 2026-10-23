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
天气页面和 A 键响应。Open-Meteo 返回 HTTP 200，深圳当前温度
`27.3 C`、湿度 `50%`、天气代码 `0`；A 键出现明确的 `A #1 OK` 确认帧，
随后重新获取天气并回到 LIVE 页面。

这是 simulation-only `PASS`。BLE 是 UART HCI offload 到 Bumble，WiFi
使用固定开放虚拟 AP；真机、原生 ESP32-S3 射频、WPA2/WPA3、RF 性能和
安全行为均未验证。

## 关键证据

- 最终 unified session：`28c804b536ce44728eda30c3da8bc709`
- 最终天气镜像 SHA256：
  `a9a2cbab28dbb899064eb435038153e124c4a3a5b8a42214d20983c2037b71e2`
- 最终镜像大小：`8388608` bytes
- `/network`：`PASS`，WiFi、公网、受控 HTTP、BLE peer 共 `14/14` 检查通过
- 公网天气：Open-Meteo HTTP `200`，响应 `782-783` bytes
- 按键：`WEATHER_BUTTON_A 1`
- 帧 SHA256：
  - 按键前：`78068c4b0d5a6441f078c9dba9a4b70a196fdb75ac62389a396bb9133974e236`
  - A 确认：`a482da9505d714fda2e6016a1f9841bb6be3bc1751de8f7ae853f43be7228367`
  - A 刷新后：`22d8e7a4c060477a3581289857ea4f9c2e25459665876713e5763f06e47f6cd9`
- 平台单测：`137/137 PASS`
- runtime coverage：`RUNTIME_COVERAGE_OK`
- peripheral catalog：`PERIPHERAL_CATALOG_OK`

## 文件

- `report.md`：复现、根因、改动、验证层级和边界
- `run.json`：结构化记录
- `code/sticks3_public_network/`：深圳天气与 A 键主验收应用
- `evidence/final-run/network-summary.json`：最终网络/BLE 检查摘要
- `evidence/final-run/device-state-summary.json`：最终电源与 IMU QOM 摘要
- `evidence/final-run/serial-summary.txt`：最终脱敏串口标记
- `evidence/final-run/ble-peer-summary.txt`：最终脱敏 BLE peer 流程
- `evidence/final-run/weather-*.png`：最终按键前后原始 framebuffer
- `evidence/final-run/build-and-test-summary.txt`：最终构建与回归结果

## 未覆盖项

- 实体 StickS3：`NOT RUN`；
- 原生 ESP32-S3 WiFi PHY / Bluetooth controller：`NOT RUN`；
- WPA2/WPA3、错误密码、重连、RF 距离/吞吐/安全：`NOT RUN`；
- 长时间运行、断网恢复、API 限流和生产天气服务 SLA：`NOT RUN`。

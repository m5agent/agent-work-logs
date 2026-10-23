# StickS3 深圳天气、公网与按键联动

- 日期：`2026-10-23`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户要求验证 StickS3 刚提交的 WiFi/BLE 模拟是否真实可用，并在公网可达时部署深圳实时天气和按键交互
- 源码版本：`m5agent/m5stack-esp-emulator @ 6ca9f83d941a88d2e777c9aa6d188abb9f1ce950`，天气应用与 StickS3 Wi-Fi-only lane 为当前工作树改动
- 环境：macOS Apple Silicon；QEMU 9.2.2；UIFlow2 v2.5.3；Bumble；无真机

## 结论

最终版本是正常形态的多城市天气应用：135x240 深色仪表盘、天气图标动画、
城市切换动画和加载指示；A 键依次切换深圳、上海、北京，B 键切换摄氏度/
华氏度。Open-Meteo 公网请求返回 HTTP 200，三座城市的温度、湿度和天气
代码与宿主直连 API 一致。用户要求的 2 分钟网页交互压测完成：240 次画面
采样、39 个不同帧、5 个 A 键事件、0 个 API/采集失败，会话保持 running。

这是 simulation-only `PASS`。BLE 是 UART HCI offload 到 Bumble，WiFi
使用固定开放虚拟 AP；真机、原生 ESP32-S3 射频、WPA2/WPA3、RF 性能和
安全行为均未验证。

## 关键证据

- 最终 unified session：`28c804b536ce44728eda30c3da8bc709`
- 最终正常 App session：`0a401a240bb54dabae4dc1febca5b542`
- 最终天气镜像 SHA256：
  `a17e7f1ef340832481d6c2c77621b9065ff45332d8ad4c1ddd25246ba6026aa0`
- 最终镜像大小：`8388608` bytes
- 正常 App `/network`：`PASS`
- 公网天气：Open-Meteo HTTP `200`，响应 `782-783` bytes
- 按键：A 键实际切换 Shenzhen -> Shanghai -> Beijing，页面帧和串口同步变化
- 2 分钟压测：240 samples、39 unique frames、frame p95 `14.44 ms`、
  0 failures、0 fatal
- UIFlow 云 WebSocket：服务器握手 `101` 后返回 `mac does not exist`；
  这是未注册模拟 MAC 的身份问题，不是公网或天气 HTTP 故障
- 帧 SHA256：
  - Shenzhen：`2f35deb81ade97487fb04c9f0206257ca7b26faf21b9489920adc969488c62d6`
  - Shanghai：`b6552c2eb4e8eed12ee45edf746bb1915426bc859880d5dcf169ce2bce4d26ea`
  - Beijing：`caca71ce8e8f46709fbd3083280ffce9f57041b7d00bb41c9ffe15d2afd71264`
- 平台单测：`137/137 PASS`
- runtime coverage：`RUNTIME_COVERAGE_OK`
- peripheral catalog：`PERIPHERAL_CATALOG_OK`

## 文件

- `report.md`：复现、根因、改动、验证层级和边界
- `run.json`：结构化记录
- `code/weather_app/`：最终正常多城市天气 App
- `code/sticks3_public_network/`：早期 probe 版本，保留作对比
- `evidence/app-final/`：三城市页面、2 分钟压测、网络与 WebSocket 诊断
- `evidence/final-run/`：早期 unified WiFi+BLE 验收证据

## 未覆盖项

- 实体 StickS3：`NOT RUN`；
- 原生 ESP32-S3 WiFi PHY / Bluetooth controller：`NOT RUN`；
- WPA2/WPA3、错误密码、重连、RF 距离/吞吐/安全：`NOT RUN`；
- 长时间运行、断网恢复、API 限流和生产天气服务 SLA：`NOT RUN`。

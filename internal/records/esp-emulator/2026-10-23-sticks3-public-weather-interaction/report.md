# StickS3 深圳天气、公网与按键联动报告

## 背景

- 来源：用户希望直接检查当前项目的 StickS3 WiFi/BLE 提交，而不是复用旧结论。
- 需求：加载 UIFlow2，确认是否真的能访问公网；公网通过后部署深圳实时天气，并验证按键有可见且可观测的响应。
- 目标：在同一虚拟 StickS3 会话中验证板级显示与按键、WiFi、公网 HTTP 和 BLE。

## 根因与关键判断

当前提交记录的 unified test image 没有保存在仓库中。直接复用现有的
`build-M5STACK_StickS3-hciuart2` 时，仓库自带 unified 探针在自定义
`UART(0)` 初始化处触发 `ESP_ERR_INVALID_STATE`，BLE 没有机会启动。

重新检查构建配置后确认，可复现变体需要同时满足：

- board `MICROPY_HW_ENABLE_UART_REPL=1`；
- NimBLE HCI 走 UART1；
- internal Bluetooth controller 禁用；
- QEMU 使用 `misc.esp32s3.wifi`；
- Device Service 的 unified runner 启动 Bumble 和受控 HTTP fixture。

重新构建后，统一探针和天气应用均能在同一 guest 中完成 WiFi 与 BLE 数据面。

## 最终正常 App 迭代

- 页面改为 135x240 hero metric：城市/LIVE、主温度、天气图标、湿度和风速、
  今日范围、底部 A/B 操作。
- 动画只更新 56x56 天气图标和 18x18 状态点；切城市时只重绘 135x56 顶部
  转场条，避免持续整屏重绘。
- A 键循环 Shenzhen -> Shanghai -> Beijing，并实际请求对应城市的 Open-Meteo；
  B 键切换摄氏/华氏。
- 用户要求的 2 分钟网页测试期间记录：240 次 frame 请求、39 个不同帧、
  3 次自动 A 输入、0 次 API 错误、0 个 `APP FATAL`。
- frame 延迟中位数 `6.93 ms`，p95 `14.44 ms`，最大 `59.22 ms`。
- 串口里的 UIFlow `transport_ws` 重连来自内建云 WebSocket。宿主握手能收到
  `101 Switching Protocols`，随后服务器以 `mac does not exist` 关闭未注册
  虚拟 MAC 的连接；这与天气 HTTP 无关。

## 改动范围

- 新增 StickS3 深圳天气应用，接入 Open-Meteo；
- A 键立即显示刷新状态并重新请求，B 键切换摄氏/华氏；
- 串口输出 DNS、HTTP、天气值、BLE 和按键标记；
- Device Service 新增 StickS3 `qemu-wifi` lane，用于不依赖 HCI peer 的
  可交互 Wi-Fi 功能测试；
- OpenAPI 与 Device Service 单测同步新 profile；
- 修正 unified 测试构建配置，使 UART0 REPL 与 UART1 HCI 同时可用。

## 执行

### 构建

- 官方 M5Burner StickS3 UIFlow2 v2.5.3 当前发布文件：
  `uiflow-21928ff1-esp32s3-spiram-8mb-sticks3-v2.5.3-20261021.bin`
- 官方合并镜像：`8384512` bytes，SHA256
  `c45d4514e21d94a6c069185e08f05851c75b4747d354c1423decdefa625e1dd3`
- 修正后的 `micropython.bin`：`4963232` bytes，SHA256
  `ed3a2cb8b40fed3151c8dab939546f4fa31e553f8a388d962dbc98e808fdc75d`
- 最终 8 MiB 天气镜像：SHA256
  `a9a2cbab28dbb899064eb435038153e124c4a3a5b8a42214d20983c2037b71e2`

### Device Service 执行

- runtime：`qemu-ble`
- profile：`uiflow2-sticks3-unified`
- session：`28c804b536ce44728eda30c3da8bc709`
- 同一 guest 完成 framebuffer、input、QOM、serial、WiFi、公网 HTTP 和 HCI BLE。

### 天气

- DNS 解析：`WEATHER_DNS_OK api.open-meteo.com`
- 公网 HTTP：`200`，响应 `782-783` bytes
- 数据：深圳 `27.3 C`、湿度 `50%`、weather code `0`

### 按键

- A 键序列：`WEATHER_BUTTON_A 1`，随后重新获取天气并刷新画面；
- 输入接口返回时，屏幕保留 `A #1 OK / REFRESHING` 确认帧；
- 刷新完成后页面回到 LIVE，A 计数为 `1`；
- 确认帧与刷新后帧 SHA256 均不同，见 `evidence/final-run/weather-*.png`。

B 键单位切换已实现并曾在早期迭代出现响应，但最终验收不依赖 B：
QEMU 的一次 tap 在最终运行中产生了重复 toggle 事件。核心验收使用
A 键，结论只覆盖 A。

### BLE

外部 Bumble peer 的完整链路为：

1. 发现 `M5-STICKS3-UNIFIED`；
2. 建立连接；
3. 发现 NUS service；
4. 订阅 TX；
5. 向 RX 写入 `M5_STICKS3_UNIFIED`；
6. guest 接收；
7. guest notify `ACK:M5_STICKS3_UNIFIED`；
8. peer 校验通过。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 正确 UART_REPL + HCI 配置构建完成，镜像结构校验通过 |
| flash | PASS（仿真） | Device Service 将完整 8 MiB 镜像作为隔离 MTD drive 启动 |
| transport | PASS | WiFi/DHCP、公网 HTTP、UART1 HCI 和 BLE NUS 均实际收发 |
| device_response | PASS | Open-Meteo 200；BLE peer 完成 NUS write/notify |
| data_behavior | PASS | A 触发刷新，串口标记与 framebuffer 同步变化 |
| visual_or_physical | PASS（仿真） | 135x240 天气帧与按键后帧可见且 hash 不同 |
| review | PASS | 平台 137/137、runtime coverage、peripheral catalog |
| real hardware | NOT RUN | 本次只使用 QEMU |

## 验证边界

- 模拟器公网经 QEMU user networking，不能证明实体 WiFi 关联实验室 AP。
- BLE 是 HCI-offload，不是原生 ESP32-S3 controller/radio 模型。
- 虚拟 AP 为固定开放网络，WPA2/WPA3 与错误密码路径未覆盖。
- Open-Meteo 是第三方公网服务；未验证 SLA、限流、证书轮换或长时运行。
- 真机验证不满足外部硬件门，因此本记录保持 internal。

## 风险与回滚

- 未进行实体烧录、擦除或其他不可逆硬件操作。
- unified 变体依赖 UART0 REPL 与 UART1 HCI 同时配置；回退到旧 HCI-only
  构建会使自带探针的 UART 初始化再次失败。
- 源工作树包含其他并行改动，因此本次没有擅自提交整个工作树；记录中的
  `code/` 保留本任务应用，构建与 profile 结果由 evidence 和 run.json 固化。

# 报告：Voice Pyramid 单电源入座全 NAK 的共享通路判别与测量点

## 问题来源与现象

`m5stack/M5_Hardware#24`，作者 `Yalaha-Technical` 在 2026-12-29T22:45:07Z 回报：

- 出厂 stock 镜像（校验摘要、8 MB）写入后，Atom 重新入座 Pyramid，仅由 Pyramid 供电、Atom 自身 USB-C 完全断开；冷启动约 2 s 内显示 warning triangle + "Echo base not connected" 并持续。
- stock 与作者固件在同一板+底座上均五颗 I2C 设备全 NAK；作者固件显示初始化前 G38/G39 空闲电平为高。
- 当天早些时候 stock factory demo 在同一对板+底座上曾正常工作（语音提示 + Wi-Fi 配网）；此后无法复现。
- STM32 `0xFF` 持久地址移动已被排除（其余四颗为硬件固定地址）。
- 作者下一步可做：放大检查 J5 12-pin 触点、量底座侧 `MAIN_3V3/SYS_3V3`、`USB_5V`、`AUDIO_VDD` 与 SDA/SCL 电平；但只有一套 AtomS3R 与 Pyramid，无法交叉换件。

## 回答的三个问题

### 1. 最一致的硬件状态变化

共享通路（J5 板对板连接器或其焊点）接触/开路，最可能落在 I2C 的 SDA/SCL（或公共地/3.3 V）上。

理由：

- 五颗芯片分属三个供电域：STM32 与 Si5351 在 `SYS_3V3`，ES8311 与 ES7210 在 `AUDIO_VDD`，AW87559 在 `USB_5V`。单路电源异常无法让五颗同时 NAK（若只掉音频轨，`SYS_3V3` 上的两颗仍应 ACK；若是主机 3.3 V 下垂，ESP32 自身会先复位/异常）。
- 唯一共用的是 J5 连接、I2C 总线与主机 3.3 V 参考。重新入座后从“曾工作”变为“确定性全 NAK”，机械接触/触点位移、插入不到位或 J5 焊点开裂比“带载氧化”更符合。
- “空闲 SDA/SCL 为高 + 对五个地址均返回干净 `ESP_ERR_NOT_FOUND`”是 SDA 或 SCL 开路时的特征：从机未收到寻址，SDA 在 ACK 位保持高电平（ESP32 内部约 45 kΩ 上拉即可维持）。若线路被拉低，探测会返回 `ESP_ERR_TIMEOUT`（stock 表 `UU`）或出现假 ACK。
- “氧化”本身不是负载相关机制：I2C 为 4.7 kΩ 上拉、微安级信号，没有“带载才失效”的模型；接触污染/氧化可作为开路后的次要原因，清理触点是测完通断后的低成本尝试。

### 2. 若 STM32 未启动，总线会是什么样

- 空闲高电平不变：SDA/SCL 空闲为高只说明没有设备拉低，不依赖 STM32 是否运行；ESP32 内部上拉在脱座时也会让线读为高（作者已确认脱座 PRE/POST-init 均为 1）。
- 只有 `0x1A` 会 NAK；ES8311（`0x18`）、ES7210（`0x40`）、AW87559（`0x5B`）、Si5351（`0x60`）各自的供电与地址固定，不受 STM32 启动门控，应继续 ACK。
- 若 STM32 固件异常拉低总线，会出现超时/总线忙或假 ACK，而不会是五地址干净的 NAK。
- 可在 `J3 ISP` pin 4 / C55 量 `NRST`（正常约 3.3 V）来排除 STM32 被按在复位中的情况。

### 3. 测量点与预期值（入座、仅底座供电、冷启动）

| 网络 / 测点 | 预期 | 说明 |
| --- | --- | --- |
| `MAIN_3V3` / `SYS_3V3`：J5 pin 3、STM32 VDD、Si5351 VDD、R22/R23 上端、`J3 ISP` pin 1 | 3.3 V ±5%（3.13–3.47 V） | 由 AtomS3R 3V3 经 J5 提供 |
| `USB_5V`：U6 `AW32901FCR` 输出/L2 输入、AW87559 VDD、U9 IN 侧 | 约 5 V（4.75–5.25 V） | 底座 USB-C 经 U6 保护开关，nEN 接地常开 |
| `AUDIO_VDD`：U9 `TPS7A2033PDBVR` 输出、ES8311/ES7210 VDD | 3.3 V ±5% | U9 EN 直连 IN，随 5 V 上电 |
| STM32 `NRST`：`J3 ISP` pin 4 / C55 | 上电后约 3.3 V | 接近 0 V 说明 STM32/复位网络异常 |
| 断电通断：J5 两侧 SDA/SCL/GND/3V3 对应脚 | 几 Ω | 开路即连接器/焊点断 |
| 断电电阻：底座 SDA/SCL 对 `MAIN_3V3` | 约 4.7 kΩ（R22/R23） | 开路说明上拉/通路断 |
| 上电波形：J5 底座侧 SDA/SCL 扫描期间 | 应有寻址边沿 | Atom 侧有边沿而底座侧无变化即锁定 J5 通路 |

补充：重新入座后放大检查 J5 弹针是否弯曲/压死（作者提到此前的检查在故障出现前）；由于只有一套硬件，交叉换件不可行，建议借第二块 AtomS3R 或 Pyramid。

## 证据边界

- 证据等级：`code-level verification`。依据公开原理图（Voice Pyramid 2025-07-28 第 1–2 页）、`m5stack/M5Echo-Pyramid-Internal-FW` @ `0cef572224ff065069a60928ae99b9caf41a5495`、stock `78/xiaozhi-esp32` @ `ae51d13ab735ebd7f0e969808cc199721557c1f6`、ESP-IDF 5.5.5 I2C 探测源码。
- 实机验证：`NOT RUN`（本机无 AtomS3R + Voice Pyramid）。
- 虚拟设备验证：`NOT RUN`（本机 Device Service 45 个 profile 含 `atoms3r` simulated/display，但无 Voice Pyramid 底座、STM32/ES8311/ES7210/AW87559/Si5351 或电源轨模型）。
- 未覆盖：作者早期“factory demo 可用”与当前失败之间的具体物理差异（是否同一供电、同一入座状态、同一镜像）；J5 实际通断与各电源轨实测值；无第二套硬件可交叉验证。

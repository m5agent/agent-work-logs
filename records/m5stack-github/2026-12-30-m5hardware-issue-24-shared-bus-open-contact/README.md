# M5_Hardware #24 stock 单电源复现后的共享通路故障判别与测量点

- 日期：`2026-12-30`（CST；对应 issue 评论 `2026-12-29T22:45:07Z`）
- 结果：`REVIEW`（code-level verification：公开原理图 + STM32 固件 + stock xiaozhi 驱动 + ESP-IDF 探测语义；实机与虚拟设备 NOT RUN）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/M5_Hardware/issues/24
- 源码版本：`m5stack/M5Echo-Pyramid-Internal-FW` @ `0cef572224ff065069a60928ae99b9caf41a5495`；`78/xiaozhi-esp32` @ `ae51d13ab735ebd7f0e969808cc199721557c1f6`；ESP-IDF 5.5.5
- 环境：macOS 主机；只读公开原理图与源码；本地 Device Service 设备列表只读查询

## 结论

本次只回答作者新增的三个问题：

1. **早期能工作、现在单电源冷启动稳定全 NAK，最一致的硬件状态变化是 Atom 与底座共享通路（J5 板对板连接或其焊点）上的接触/开路故障，而不是负载导致的电源轨下垂、STM32 启动失败或“带载氧化”。** 五个从设备横跨 `SYS_3V3`、`AUDIO_VDD`、`USB_5V` 三个供电域，唯一共用的是 J5 通路、I2C 总线与主机 3.3 V 参考；且“空闲 SDA/SCL 为高 + 每个地址干净 `ESP_ERR_NOT_FOUND`”正是 SDA 或 SCL 在到达底座前开路的特征（主机内部上拉维持高电平，从机收不到寻址）。机械接触/回弹针移位、插入不到位或 J5 焊点开裂比“带载氧化”更符合现象；氧化/污染可以抬高接触电阻，可在测完通断后作为低成本清理项尝试。
2. **若 STM32 自身未启动，SDA/SCL 仍会空闲为高；但只有 `0x1A` 会 NAK，其余四颗应继续 ACK。** ES8311/ES7210 由 `AUDIO_VDD` 供电，AW87559 由 `USB_5V` 供电，Si5351 由 `SYS_3V3` 供电且不受 STM32 门控；因此五颗全 NAK 不能由 STM32 单点故障解释。若 STM32 异常拉低总线，应出现 `ESP_ERR_TIMEOUT` 或总线卡死，而不是五次干净 NAK。另需注意：空闲高不能证明底座 4.7 kΩ 上拉已接通——ESP32 内部约 45 kΩ 上拉本身就能把线拉高。
3. **测量点与预期值（入座、仅底座供电、冷启动时在底座侧测量）：**
   - `MAIN_3V3` / `SYS_3V3`（J5 pin 3、STM32 VDD、Si5351 VDD、R22/R23 上端、`J3 ISP` pin 1）：`3.3 V ±5%`（约 3.13–3.47 V）。
   - `USB_5V`（U6 `AW32901FCR` 输出 / L2 输入、AW87559 VDD、U9 IN 侧）：约 `5 V`（接口处 4.75–5.25 V 内）。
   - `AUDIO_VDD`（U9 `TPS7A2033PDBVR` 输出、ES8311/ES7210 VDD）：`3.3 V`（U9 EN 直连 IN，随 5 V 上电）。
   - STM32 `NRST`（`J3 ISP` pin 4 / C55）：上电后应约 `3.3 V`；若接近 0 V，说明 STM32 或其复位网络异常。
   - 断电通断（万用表电阻/通断档）：J5 两侧 SDA/SCL/GND/3V3 对应脚连通（几 Ω）；底座侧 SDA/SCL 对 `MAIN_3V3` 经 R22/R23 约 4.7 kΩ，测得开路说明连接器或焊点断开；同时放大检查重新入座后的 J5 弹针是否弯曲/压死（此前检查发生在故障出现前）。
   - 上电时用示波器/逻辑分析仪在 J5 底座侧抓一次扫描：Atom 侧有寻址边沿而底座侧 SDA/SCL 无变化，即锁定 J5 通路/接触。

## 关键证据

- 原理图第 1–2 页（2025-07-28）：供电树 `USB_IN -> U6 -> USB_5V -> L2 -> U9 -> AUDIO_VDD`；ES8311/ES7210 由 `AUDIO_VDD`、AW87559 由 `USB_5V`、Si5351/STM32 由 `SYS_3V3`；R22/R23 4.7 kΩ 上拉到 `MAIN_3V3`；`J5` pin 3 为 `SYS_3V3`；`J3 ISP` pin 1–5 为 `SYS_3V3/SWCLK/SWDIO/RST/GND`。
- STM32 固件：`Core/Src/i2c.c:28-88`、`Core/Src/main.c:384-408,448-466`（PA11/PA12 AF6 开漏、HSI 启动、I2C 超时重初始化）。
- stock xiaozhi：`main/boards/m5stack/atoms3r-echo-pyramid/atoms3r_echo_pyramid.cc:555-674,855-866`（`I2C_NUM_1`、G38/G39、内部上拉、`i2c_master_probe`、`CheckPyramidConnection` 错误界面）。
- ESP-IDF 5.5.5：`components/esp_driver_i2c/i2c_master.c:1361-1408`（干净 NAK → `ESP_ERR_NOT_FOUND`；超时 → `ESP_ERR_TIMEOUT`；空闲上拉约 45 kΩ）。
- 本地 Device Service 只读查询：45 个 profile，含 `atoms3r`（esp32sim simulated/display）；无 Voice Pyramid 底座 profile，也无 STM32G030/ES8311/ES7210/AW87559/Si5351 或电源轨模型。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/shared-bus-and-rail-evidence.md`：原理图/源码/设备列表证据摘录
- `patches/`、`code/`：不适用（只读核对，未修改任何仓库）

## 未覆盖项

- 实机验证：`NOT RUN`（本机无 AtomS3R + Voice Pyramid 实物；无法测量电源轨、通断或总线波形）。
- 虚拟设备验证：`NOT RUN`（`atoms3r` profile 未建模 Voice Pyramid 底座、五颗 I2C 从机与电源轨，无法执行该路径）。
- 入座全 NAK 的直接根因仍未定位；需作者按上述测量点确认 J5/I2C 通路与各电源轨，并确认早期成功时的供电/入座条件是否相同。
- 作者只有一套 AtomS3R + Pyramid，无法交叉换件；建议借第二块 AtomS3R 或 Pyramid。

## 已发布回复

- <https://github.com/m5stack/M5_Hardware/issues/24#issuecomment-8202395721>
  （1 条，英文，仅回答本轮新增的共享通路判别、STM32 未启动总线行为与测量点问题；issue 仍 OPEN，未 close、未 push 外部仓库、未改他人仓库）

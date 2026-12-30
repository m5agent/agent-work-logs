# 报告：Voice Pyramid 单底座供电 SCL/SDA 接近 0 V 的轨道来源核对

## 问题来源与作者新证据

`m5stack/M5_Hardware#24`，作者 `Yalaha-Technical` 在 2026-12-30T00:17:56Z 回报底座单独供电（Atom 未入座）的万用表读数：

- 断电二极管档：GND→SCL 0.54 V、GND→SDA 0.53 V；作者判断为防静电二极管正常。
- 断电电阻：SCL→GND 27.5 kΩ、SCL→SDA 9.4 kΩ（约 2×4.7 kΩ，经 MAIN_3V3 串联）、5V→GND 10 MΩ。
- 上电（底座供电、Atom 未入座）：5V→GND 5.03 V、SCL→GND 0.05 V、SDA→GND 0.04 V。
- 作者解释：上拉经 R22/R23 接 MAIN_3V3，正常应空闲 3.3 V；现在两线近 0 V。候选原因：(1) MAIN_3V3 轨死/开（稳压器故障）；(2) 芯片（疑 STM32 锁死）拉低两线，但与入座干净 NAK 不符。
- 作者计划下一步（Atom 仍未入座、底座供电）：量 R22/R23 上端或 J3 pin 1 的 MAIN_3V3（期望 3.3 V）、J3 pin 4 STM32 NRST（期望 3.3 V）、STM32 VDD / Si5351 VDD 的 SYS_3V3；并问测点是否正确、是否建议在联系 M5Stack 支持前补测断电对地电阻。

## 原理图事实

Voice Pyramid 公版原理图（2025-07-28，第 2 页，`sche_ECHOPyramid_page_02.png`）：

- `U8` 为 Atom S3R 接口符号：pin 9 `3V3 -> MAIN_3V3`，pin 4 `5V -> MAIN_5V`，pin 1/2 为 G39/G38，pin 3 为 GND，pin 5–8 为 G8/G7/G6/G5。
- `J4 CONNECT_12P`：pin 1/2 `MAIN_5V`，pin 3 `MAIN_3V3`，pin 4 G39，pin 5 G38，pin 6 G8，pin 7 GND，pin 8 G7，pin 10 G6，pin 12 G5。
- `J5 CONNECT_12P`：pin 1/2 `SYS_5V`，pin 3 `SYS_3V3`，pin 4 `I2C_SCL_G39`，pin 5 `I2C_SDA_G38`，pin 6 `I2S_LRCK_GPIO8`，pin 7 GND，pin 8 `I2S_DIN_MOSI_GPIO7`，pin 10 `I2S_SCLK_GPIO6`，pin 12 `I2S_ASDOUT_MISO_GPIO5`。
- `R22`（4.7 kΩ/1%，接 G39/SCL）与 `R23`（4.7 kΩ/1%，接 G38/SDA）上端为 `MAIN_3V3`。
- `SYS_3V3` 接 STM32 `VDD/VDDA`（U5 pin 4）、`J3 ISP` pin 1、Si5351 `VDD`。
- 底座供电：`USB_IN -> U6 AW32901FCR -> USB_5V`（nEN 经 R21 0 Ω 接地，OVLO 接地）；`USB_5V -> U7 CH213K -> SYS_5V`（页面标注“Atom_S3R单向供电”，接 J5 pin 1/2）；`USB_5V -> L2 100R -> U9 TPS7A2033PDBVR -> AUDIO_VDD`（EN 直连 IN）。
- 因此底座上不存在产生 `MAIN_3V3`/`SYS_3V3` 的稳压器：这一 3.3 V 由 AtomS3R 自身 3.3 V 稳压器（AtomS3R 原理图 U2 `JW5712`，输入 VIN_5V）产生，再经 J4/J5 pin 3 送入底座 `SYS_3V3` 与上拉。Atom 未入座时该轨与上拉均无电源。

## 逐项解释作者读数

| 作者读数 | 与原理图核对 |
| --- | --- |
| `5V->GND = 5.03 V` | 底座 USB-C 经 U6 到 USB_5V 正常，输入通路无问题 |
| `SCL–SDA = 9.4 kΩ` | 等于 R22+R23（2×4.7 kΩ）经浮空 `MAIN_3V3` 串联，两个上拉都在且没有低阻跨接 |
| `SCL->GND = 27.5 kΩ` | 与上拉网络经浮空轨的漏电/ESD 网络一致，未出现短路 |
| `GND->SCL/SDA = 0.54/0.53 V` | 与作者判断一致，ESD 二极管正常 |
| 上电 `SCL/SDA ≈ 0.05/0.04 V` | Atom 未入座 → `MAIN_3V3` 无源，R22/R23 无法上拉；同时 STM32/Si5351 也因 `SYS_3V3=0 V` 失电，ESD 钳位可进一步把线压在 0 V 附近。属预期，不区分“死轨”与“芯片拉低” |

## 回答要点

1. **实验设置修正**：`MAIN_3V3`、`SYS_3V3`、`J3 ISP` pin 1、STM32 `NRST` 在 Atom 未入座时都应为 0 V，不是测点错，而是设置无源。底座单独供电时唯一应存在的 3.3 V 轨是 `AUDIO_VDD`（U9 OUT、ES8311/ES7210 VDD）。
2. **入座测量**：R22/R23 上端 `MAIN_3V3` 与 `J3 ISP` pin 1 `SYS_3V3` 都应约 3.3 V ±5%，`NRST`（J3 pin 4）约 3.3 V。若 Atom 自身 3V3 正常而底座侧 `SYS_3V3` 为 0 V → J4/J5 pin 3 接触/焊点开路；若 `SYS_3V3=3.3 V` 而 SCL/SDA 仍低 → 总线被某器件拉低/钳位，先查 NRST，再在底座侧用示波器定位。
3. **断电对地电阻**：建议测（Atom 未入座）：`MAIN_3V3/SYS_3V3`、`AUDIO_VDD`、SCL/SDA 对 GND；不应出现 <10 Ω 级低阻；kΩ 级以上（含未上电器件 ESD/漏电）属正常。另测 J5 pin 3 到 R22/R23 上端通断（几 Ω）可直接验证 J5 3.3 V 通路。
4. **支持工单**：单底座 0 V 本身不能证明底座稳压器故障（底座没有该稳压器）；应以入座 `SYS_3V3` 实测与 J5 pin 3 通断来区分 J5 接触/焊点问题与底座侧短路/拉低。

## 证据边界

- 证据等级：`code-level verification`（Voice Pyramid 原理图第 1–2 页 2025-07-28；AtomS3R 原理图 C126 的 3.3 V 来源；此前固定版本的固件/驱动核对）。
- 实机验证：`NOT RUN`（本机无 AtomS3R + Voice Pyramid）。
- 虚拟设备验证：`NOT RUN`（本机 Device Service 45 个 profile 含 `atoms3r` simulated/display，但无 Voice Pyramid 底座、五颗从机与电源轨模型；本轮为电气测量问题）。
- 未覆盖：作者实际 J5 通断、入座各轨电压、底座总线是否被某器件拉低；入座全 NAK 根因仍未定位。

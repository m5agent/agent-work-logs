# 单底座供电测量与原理图核对证据

## 1. 作者新测量（2026-12-30T00:17:56Z，comment 8204499556）

底座单独供电、Atom 未入座：

- 断电二极管档：GND→SCL = 0.54 V，GND→SDA = 0.53 V。
- 断电电阻：SCL→GND = 27.5 kΩ，SCL→SDA = 9.4 kΩ，5V→GND = 10 MΩ。
- 上电（底座供电、Atom 未入座）：5V→GND = 5.03 V，SCL→GND = 0.05 V，SDA→GND = 0.04 V。

作者候选解释：MAIN_3V3 死/开（稳压器故障）或芯片（STM32 锁死）拉低两线。作者下一步计划测 R22/R23 上端或 J3 pin 1 的 MAIN_3V3、J3 pin 4 的 STM32 NRST、STM32/Si5351 VDD 的 SYS_3V3，并询问测点正确性与是否补测断电对地电阻。

## 2. Voice Pyramid 原理图（2025-07-28，第 2 页 `sche_ECHOPyramid_page_02.png`）

- U8 Atom S3R 接口符号：pin 9 `3V3 -> MAIN_3V3`；pin 4 `5V -> MAIN_5V`；pin 1/2 `G39/G38`；pin 5–8 `G8/G7/G6/G5`；pin 3 GND。
- J4 `CONNECT_12P`：pin 1/2 `MAIN_5V`、pin 3 `MAIN_3V3`、pin 4 G39、pin 5 G38、pin 6 G8、pin 7 GND、pin 8 G7、pin 10 G6、pin 12 G5。
- J5 `CONNECT_12P`：pin 1/2 `SYS_5V`、pin 3 `SYS_3V3`、pin 4 `I2C_SCL_G39`、pin 5 `I2C_SDA_G38`、pin 6 `I2S_LRCK_GPIO8`、pin 7 GND、pin 8 `I2S_DIN_MOSI_GPIO7`、pin 10 `I2S_SCLK_GPIO6`、pin 12 `I2S_ASDOUT_MISO_GPIO5`。
- R22（SCL，4.7 kΩ/1%，串到 G39）与 R23（SDA，4.7 kΩ/1%，串到 G38）上端 `MAIN_3V3`。
- `SYS_3V3` 连接 STM32 U5 pin 4 `VDD/VDDA`、`J3 ISP` pin 1、Si5351 VDD。
- 供电链：`USB_IN -> U6 AW32901FCR -> USB_5V`；`USB_5V -> U7 CH213K -> SYS_5V`（标注“Atom_S3R单向供电”，接 J5 pin 1/2）；`USB_5V -> L2 100R@100MHz -> U9 TPS7A2033PDBVR -> AUDIO_VDD`（EN 与 IN 直连）。
- 底座上没有产生 `MAIN_3V3`/`SYS_3V3` 的稳压器；该 3.3 V 来自 AtomS3R 自身 3.3 V 稳压器。
- 第 2 页还显示 `USB_5V` 经 R24 4.7 kΩ 到 LED1（NC），`ADC_CH3` 分压 R25/R26 10 kΩ 到 STM32 PA3；`J3 ISP` pin 1–5 = SYS_3V3/SWCLK/SWDIO/RST/GND；U5 NRST 由 R17 2 kΩ 上拉（至 SYS_3V3）与 C55 4.7 µF 对地组成；STM32 PA11/PA12 = STM_SCL/STM_SDA。

## 3. AtomS3R 原理图（C126）

- 3.3 V 由 U2 `JW5712` 从 `VIN_5V` 产生 `VDD_3V3`（`VIN/EN` 接 `VIN_5V`，SW 经 L1 输出 `VDD_3V3`）。
- AtomS3R 自身不含 J4/R22/R23；`MAIN_3V3` 的源头是 AtomS3R 的 3.3 V 输出。

## 4. 读数核对

- `5V->GND = 5.03 V`：USB_5V 正常，U6 输入保护开关通路正常。
- `SCL–SDA = 9.4 kΩ`：R22+R23 = 2×4.7 kΩ，经浮空 `MAIN_3V3` 串联；两上拉完整且两线之间无低阻跨接。
- `SCL->GND = 27.5 kΩ`：无短路；与浮空轨及未上电器件 ESD/漏电网络一致。
- `GND->SCL/SDA = 0.54/0.53 V`：ESD 保护二极管正常。
- `SCL/SDA ≈ 0.04–0.05 V`（底座上电、Atom 未入座）：`MAIN_3V3` 无源，R22/R23 无法拉高；STM32/Si5351 也因 `SYS_3V3=0 V` 失电，其 I2C 引脚 ESD 钳位进一步把两线留在 0 V 附近。两种假设（轨无源 vs 芯片拉低）在此设置下读数相同，无法区分。
- 底座单独供电时唯一应存在的 3.3 V 轨：`AUDIO_VDD`（U9 OUT、ES8311/ES7210 VDD）。

## 5. 本地 Device Service（2026-12-30 查询）

- `GET http://127.0.0.1:8787/api/v1/devices`：45 个 profile；含 `atoms3r`（esp32sim，simulated/display）；无 Voice Pyramid/Echo Pyramid 底座 profile，也无 STM32G030/ES8311/ES7210/AW87559/Si5351 或电源轨模型。

# Voice Pyramid 音频电源轨与时序证据摘录

## 公开原理图

- 产品页：<https://docs.m5stack.com/en/atom/Echo_Pyramid>
- 原理图第 1 页（音频）：<https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1214/sche_ECHOPyramid_page_01.png>
- 原理图第 2 页（主控电源）：<https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1214/sche_ECHOPyramid_page_02.png>
- 原理图标题栏日期：2025-07-28。

关键网络（目视核对高分辨率页面）：

- U6 `AW32901FCR`：`IN_A/IN_B` 接 `USB_IN`，`OUT` 接 `USB_5V`；`nEN` 经 `R21 0R/1%` 接 GND；`OVLO` 接 GND；`R20` 标 NC。
- U9 `TPS7A2033PDBVR`：`IN` 经 `L2 100R@100MHz` 来自 `USB_5V`，`EN` 与 `IN` 相连，`OUT` 为 `AUDIO_VDD`。
- ES8311：`PVDD/DVDD/AVDD` 接 `AUDIO_VDD`；CE 接 GND，地址标注 0x18。
- ES7210：`VDDP/VDDA/VDDD` 接 `AUDIO_VDD`；AD0/AD1 接 GND；产品文档标注地址 0x40。
- SI5351：`VDD` 接 `SYS_3V3`；地址标注 0x60。
- AW87559：`VDD` 接 `USB_5V`；`RSTN` 接 `SPK_RST`（R5 上拉到 `SYS_3V3`）；地址标注 0x5B。
- STM32G030F6P6：`PB7` 标为 `SPK_RST`；`PA3` 接 `ADC_CH3`（USB_5V 经 R25/R26 10K 分压）；I2C 上拉 R22/R23 4.7K 接 `MAIN_3V3`。

## 官方 STM32 固件

- 仓库：`m5stack/M5Echo-Pyramid-Internal-FW`
- commit：`0cef572224ff065069a60928ae99b9caf41a5495`
- `code/Echo_Pyramid_APP/Core/Inc/main.h`：`FIRMWARE_VERSION` 0x02；`I2C_ADDR_REG_DEFAULT` 0x1A；`SPK_RESTART_TIME` 100；`SPK_RESTART_REG_ADDR` 0xA0；`USB_5V_REG_ADDR` 0xB0。
- `code/Echo_Pyramid_APP/Core/Src/gpio.c:51-59`：`MX_GPIO_Init()` 中 `LL_GPIO_SetOutputPin(SPK_RST_GPIO_Port, SPK_RST_Pin)` 后把 PB7 配置为推挽输出、上拉。
- `code/Echo_Pyramid_APP/Core/Src/main.c:206-211`：I2C 收到 `reg 0xA0` 且值为 `0x01` 时置 `spk_restart_reg=1`。
- `code/Echo_Pyramid_APP/Core/Src/main.c:284-295`：`app_handle_spk_restart()` 首次拉低 PB7，经过 `SPK_RESTART_TIME`（100 ms）后拉高并清零请求。
- `code/Echo_Pyramid_APP/Core/Src/main.c:437-439`：主循环在 `spk_restart_reg==1` 时调用 `app_handle_spk_restart()`。
- `protocol/M5Stack_Echo_Pyramid_I2C_Protocol_V2.pdf`（2026-02-28）：`0xA0` 写 1 复位 SPK；`0xB0` 读 USB 5V 电压 `(Voltage_H << 8) | Voltage_L` mV；默认地址 `0x1A`。

## 官方驱动库

- 仓库：`m5stack/M5Echo-Pyramid`
- commit：`773d837cb1e30452a6e4e8b02de1ad6b97eeffd2`
- `src/M5EchoPyramid.cpp:23-31`（Arduino）与 `:43-51`（ESP-IDF）：
  - `_bus.begin(...)`
  - `_si5351.begin()`
  - `initI2S(...)`（内部先 `_si5351.setMCLK(mclk)`，随后 `delay(10)`）
  - `_es7210.begin(mclk_hz, sample_rate, ES7210_INPUT_MIC1 | ES7210_INPUT_MIC3)`
  - `_es8311.begin(mclk_hz, sample_rate)`
  - `_stm32.begin()`
  - `_pa.begin()`
- `src/STM32Ctrl.cpp:13-18`：`STM32Ctrl::begin()` 调用 `resetSpeaker()`（向 `0x1A` 的 `0xA0` 写 1）后 `delay(100)`。
- `src/AW87559.cpp:13-29`：`AW87559::begin()` 先 `delay(10)`，读寄存器 `0x00`，要求 ID 为 `0x5A`，随后写 `SYSCTRL` 使能软件/Boost/PA 并设置 16.5 dB 增益。
- 默认引脚（`M5EchoPyramid.h`）：SDA 38、SCL 39、BCLK 6、LRCK 8、DIN/DOUT 5/7；采样率支持 16k/44.1k/48k。

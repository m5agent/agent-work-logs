# Voice Pyramid STM32 I2C 寄存器与 USB_5V 证据摘录

## 源码版本

- `m5stack/M5Echo-Pyramid-Internal-FW` @ `0cef572224ff065069a60928ae99b9caf41a5495`
- `m5stack/M5Echo-Pyramid` @ `773d837cb1e30452a6e4e8b02de1ad6b97eeffd2`
- `78/xiaozhi-esp32` @ `ae51d13ab735ebd7f0e969808cc199721557c1f6`
- 协议：`protocol/M5Stack_Echo_Pyramid_I2C_Protocol_V2.pdf`（2026-02-28，FW Version 0x02）

## STM32 固件寄存器处理（main.c / main.h）

- `main.h:125-152`：
  - `FIRMWARE_VERSION = 0x02`
  - `TOUCH_BUTTON_STATUS_REG_ADDR = 0x00`
  - `RGB1_BRIGHTNESS_REG_ADDR = 0x10`，`RGB2_BRIGHTNESS_REG_ADDR = 0x11`
  - `RGB1_STATUS_REG_ADDR = 0x20`，`RGB2_STATUS_REG_ADDR = 0x60`
  - `SPK_RESTART_REG_ADDR = 0xA0`，`SPK_RESTART_VALUE = 0x01`，`SPK_RESTART_TIME = 100`
  - `USB_5V_REG_ADDR = 0xB0`
  - `FLASH_WRITE_BACK_REG_ADDR = 0xF0`
  - `IAP_UPDATE_REG_ADDR = 0xFD`
  - `SW_VER_REG_ADDR = 0xFE`
  - `I2C_ADDR_REG_ADDR = 0xFF`（默认 0x1A，范围 0x08–0x77）
- `main.c:155-270`（`Slave_Complete_Callback`）：
  - 多字节写：0x10–0x11 亮度（≤100）；0x20–0x57 / 0x60–0x97 RGB（56 字节）；0xA0 仅 len==2 且 value==1 触发 SPK 复位；0xF0 写 1/2 保存亮度到 Flash；0xFD 写 1 调用 `NVIC_SystemReset()`；0xFF 改 I2C 地址并写 Flash、立即 `user_i2c_init()`。
  - 单字节读：0x00–0x03 返回触摸状态剩余字节；0x10–0x11 返回亮度；0x20–0x57 / 0x60–0x97 返回 RGB；0xB0–0xB1 返回 `usb_5v_reg` 小端两字节；0xFE 返回固件版本；0xFF 返回当前地址。
- `main.c:284-295,437-439`：`app_handle_spk_restart()` 首次拉低 PB7，100 ms 后拉高并清零请求。
- `main.c:344-367`：`user_adc_update_usb_5v()` 读取 VREFINT 计算 VDDA，再读取 ADC_CHANNEL_3（PA3，USB_5V 经 R25/R26 10K 分压），20 次采样平均，`usb_5v_reg = temp * 2`；采样失败保留旧值。
- `main.c:458-461`：主循环每 1000 ms 调用一次 `user_adc_update_usb_5v()`；`usb_5v_reg` 初值为 0（`main.c:60`），故 STM32 启动后约 1 s 内读出 0。
- `main.c:448-455`：I2C 停止超时计数 > 50 时，DeInit 并重新初始化 I2C2，`HAL_Delay(500)`，不触发 MCU 复位。
- `main.c:466`、`iwdg.c:28-44`：内部独立看门狗 IWDG（预分频 16、重载 4095）在主循环喂狗；I2C 无看门狗寄存器。
- `gpio.c:51-59`：GPIO 初始化将 PB7 `SPK_RST` 置高。

## 协议 PDF 核对

- V2 寄存器表：0x00 触摸按键 R；0x10 RGB 亮度 R/W（0–100，默认 50）；0x20/0x60 两路 RGB R/W（每颗 B/G/R，共 14 颗）；0xA0 SPK Reset W（写 1）；0xB0 USB 5V R（`(H<<8)|L` mV）；0xF0 保存亮度到 Flash W。
- 文档笔误：PDF 表格将 Firmware Version 与 I2C Address 也写成 0xF0；STM32 源码实际使用 0xFE 与 0xFF。

## 官方驱动与 stock 固件

- `STM32Ctrl.cpp:13-18`：`begin()` 只调用 `resetSpeaker()`（0xA0=1）并 `delay(100)`；`getUSB5V()`（`STM32Ctrl.cpp:139-150`）存在但未被初始化流程调用。
- `AW87559.cpp:13-29`：`begin()` 读 ID 0x00==0x5A 后写 SYSCTRL 使能 SW/Boost/PA，设置增益 16.5 dB；未改 boost 目标与峰值电流，沿用默认值。
- `AW87559.h:229-290`：boost 目标 6.5–9.5 V（默认 9.5 V）；boost 峰值电流 2.0–4.5 A（默认 3.5 A）。
- `atoms3r_echo_pyramid.cc`：探测重试 20×250 ms；初始化 SI5351 → STM32 复位 100 ms → AW87559；全程不读取 0xB0。
- 器件公开参数：AW87559FCR Power Supply (Min/Max) 2.8 V / 5.5 V，PVDD 9 V（AWINIC 产品页）。

## 设备列表核对（2026-12-29）

- 本地 Device Service `/api/v1/devices` 返回 45 个 profile，包含 `atoms3r`（esp32sim，simulated/display）。
- 无 Voice Pyramid 底座 profile；响应中不含 Pyramid 文本；未建模 STM32G030、AW87559、ES8311、ES7210、Si5351 或音频电源轨。

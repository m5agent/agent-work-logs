# 入座后 I2C 全 NAK 核对证据摘要

## 原理图（Voice Pyramid，2025-07-28，`sche_ECHOPyramid.pdf` 第 1/2 页）

- I2C_SDA_G38 / I2C_SCL_G39 上拉：R23（SDA，4.7 kΩ/1%）与 R22（SCL，4.7 kΩ/1%），上端接 `MAIN_3V3`。
- `MAIN_3V3` 接 U8（Atom S3R）pin9 `3V3` 及 J4 pin3；底座主机接口 J5 pin3 为 `SYS_3V3`；STM32 VDD/VDDA 接 `SYS_3V3`。
- STM32：PA11[PA9]=STM_SCL、PA12[PA10]=STM_SDA（I2C2）；NRST 接 R17 2 kΩ/1% 上拉与 C55 4.7 µF 对地，`I2C_InitStruct` 开 `LL_I2C_EnableClockStretching`。
- 供电：`USB_IN -> U6 AW32901FCR -> USB_5V -> U9 TPS7A2033 -> AUDIO_VDD`；`USB_5V -> U7 CH213K -> SYS_5V` 供主机。

## STM32 固件（`m5stack/M5Echo-Pyramid-Internal-FW` @ `0cef572224ff065069a60928ae99b9caf41a5495`）

- `Core/Src/i2c.c:28-88`：`MX_I2C2_Init()` 才将 PA11/PA12 配为 AF6 开漏+上拉并初始化 I2C2；此前为复位态高阻。`user_i2c_init()` 同样配置。
- `Core/Src/main.c:384-408`：`HAL_Init -> SystemClock_Config -> MX_GPIO_Init -> MX_DMA_Init -> MX_I2C2_Init -> ... -> user_i2c_init -> i2c2_it_enable`。
- `Core/Src/main.c:475-505`：时钟源为 HSI + PLL（无外部晶振），启动快。
- `Core/Src/i2c_ex.c:85-165`：从机中断处理只在地址匹配/总线事件时动作；`main.c:448-466` 仅超时重初始化 I2C2，不拉低总线。

## stock xiaozhi（`78/xiaozhi-esp32` @ `ae51d13ab735ebd7f0e969808cc199721557c1f6`）

- `main/boards/m5stack/atoms3r-echo-pyramid/atoms3r_echo_pyramid.cc:32-33`：`PYRAMID_POWER_ON_RETRY_COUNT 20`、`DELAY 250 ms`。
- `:555-573`：I2C_NUM_1，SDA G38，SCL G39，`enable_internal_pullup = 1`。
- `:576-631`：`I2cDetect()` 扫描 0x00–0x7F，`i2c_master_probe(..., 200 ms)`；`WaitForPyramidConnection()` 重试 20 次；not connected 时显示错误并每 1 s 轮询，重连后 `esp_restart()`。
- `:666-674`：只有连接后才初始化 Si5351/STM32/AW87559。
- `main/boards/common/i2c_device.cc:14`：设备句柄 `scl_speed_hz = 400 kHz`。
- ESP-IDF 5.5.5 `components/esp_driver_i2c/i2c_master.c:1361-1400`：`i2c_master_probe` 独立设置 100 kHz 时序和 20 ms SCL 超时；NAK 返回 `ESP_ERR_NOT_FOUND`，超时返回 `ESP_ERR_TIMEOUT`。

## 官方文档

- https://docs.m5stack.com/en/atom/Echo_Pyramid ：Power Supply Note 要求仅通过金字塔底部 USB Type-C 或 HY2.0-4P 供电，其他供电来源可能导致无法正常启动。

## 本地 Device Service（2026-12-29 查询）

- `GET http://127.0.0.1:8787/api/v1/devices`：45 个 profile；含 `atoms3r`（esp32sim，simulated/display），无 Voice Pyramid 底座 profile，也无 STM32G030/ES8311/ES7210/AW87559/Si5351/音频轨模型。

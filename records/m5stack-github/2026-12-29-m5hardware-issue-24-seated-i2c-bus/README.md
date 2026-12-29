# M5_Hardware #24 Voice Pyramid 入座后全 I2C NAK 分析

- 日期：`2026-12-29`
- 结果：`REVIEW`（code-level verification：公开原理图 + STM32 固件 + stock xiaozhi 驱动；实机与虚拟设备 NOT RUN）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/M5_Hardware/issues/24
- 源码版本：`m5stack/M5Echo-Pyramid-Internal-FW` @ `0cef572224ff065069a60928ae99b9caf41a5495`；`m5stack/M5Echo-Pyramid` @ `773d837cb1e30452a6e4e8b02de1ad6b97eeffd2`；`78/xiaozhi-esp32` @ `ae51d13ab735ebd7f0e969808cc199721557c1f6`
- 环境：macOS 主机；只读公开原理图 PDF/PNG；只读 clone 公开仓库；本地 Device Service 设备列表只读查询

## 结论

本次回答作者第三轮新增的四个问题并分析入座后所有底座 I2C 从设备 NAK 的现象：

1. **STM32 不会在自身启动期间拉住/复位 I2C 总线。** PA11/PA12（I2C2 SCL/SDA）复位态为高阻，`MX_I2C2_Init()` 才配置为 AF6 开漏并开内部上拉；固件只在传输期间驱动总线。STM32 使用 HSI、无外部晶振，3.3V 后数毫秒即可运行；`NRST` 上只有 R17 2 kΩ 与 C55 4.7 µF（到 0.7 VDD 约 16 ms），仍早于 ESP32 `app_main`。它开启了从机时钟 stretching，若在忙时被访问可能拉住 SCL（主机需超时），但不能解释其余四个设备同时 NAK。
2. **I2C 上拉在金字塔侧，但参考的是 AtomS3R 自己的 3.3V 轨。** R22/R23 4.7 kΩ 上拉到 `MAIN_3V3`；原理图中 `MAIN_3V3` 为 AtomS3R 3V3 引脚（U8 pin9 / J4 pin3），底座主机接口 J5 pin3 的 `SYS_3V3` 由同一主机提供。ESP32 在运行则上拉电源必然存在，不存在“底座上拉尚未使能”的时序窗口。stock xiaozhi 还额外设置 `enable_internal_pullup = 1`。
3. **Factory demo 确实会用延迟和重试掩盖早期探测失败。** `InitializeI2c()` 之后立即 `WaitForPyramidConnection()`：整表扫描（`i2c_master_probe` 200 ms 超时，驱动内部固定 100 kHz），最多 20 次 × 250 ms；仍失败则 `CheckPyramidConnection()` 初始化屏幕、显示 “Echo Pyramid not connected”、每 1 s 轮询直至重连后重启；只有在五个设备（含 Si5351）全部 ACK 后才调用 `InitializePyramidDevices()`。设备句柄在识别后才用 400 kHz。
4. **没有座位检测 GPIO。** 主机接口只有 3.3V/5V、I2C、I2S、GND；底座是否在位只能通过 I2C ACK（如 0x1A）判断。

对作者新证据的判断：四个 NAK 设备横跨 `AUDIO_VDD`、`USB_5V`、`SYS_3V3` 三个供电域，且上拉轨在 ESP32 运行时必然有效，因此更像共享总线/主机 I2C 配置或时序问题，而不是单路电源轨或 STM32 门控。`CKPT 3` 之后没有 `CKPT 4`，最可能是 `probe mask=0` 时仍继续访问 Si5351（0x60）首笔 I2C 写失败导致 abort/复位循环或阻塞；1.0–1.2 W 稳态与黑屏不能排除静默复位循环（未记录 reset reason）。建议对照 stock 配置（`I2C_NUM_1`、G38/G39、内部上拉、probe 100 kHz）、记录 `esp_reset_reason()`/panic 与每地址原始错误码（TIMEOUT vs NOT_FOUND）、确认入座时 Atom 自身 USB-C 未接（官方文档要求只从金字塔 USB-C/HY2.0-4P 供电）。

作者固件在底座上的实际根因仍未定位。

## 关键证据

- 原理图第 1–2 页（2025-07-28，`sche_ECHOPyramid.pdf`）：R22/R23 4.7 kΩ 到 `MAIN_3V3`；U8 pin9 `3V3 -> MAIN_3V3`；J4 pin3 `MAIN_3V3`；J5 pin3 `SYS_3V3`；STM32 VDD=`SYS_3V3`；R17 2 kΩ + C55 4.7 µF 接 STM32 `NRST`。
- STM32 固件：`Core/Src/i2c.c:28-88`（PA11/PA12 AF6 开漏+上拉、开时钟 stretching）、`Core/Src/main.c:384-408`（初始化顺序）、`main.c:475-505`（HSI+PLL）、`Core/Src/i2c_ex.c:35-44`、`Core/Src/gpio.c:47-58`。
- stock xiaozhi：`main/boards/m5stack/atoms3r-echo-pyramid/atoms3r_echo_pyramid.cc:32-33,555-573,576-631,633-665,856-865`；`main/boards/common/i2c_device.cc:14`（400 kHz device handle）。
- ESP-IDF 5.5.5：`components/esp_driver_i2c/i2c_master.c:1361-1400`（`i2c_master_probe` 强制 100 kHz，20 ms SCL timeout）。
- 官方产品文档 Power Supply Note：只通过 Pyramid 底部 USB Type-C 或 HY2.0-4P 供电，其他供电方式可能导致无法正常启动。
- 设备列表（2026-12-29 查询）：45 个 profile，含 `atoms3r`（esp32sim，simulated/display）；无 Voice Pyramid 底座 profile，也无 STM32G030/AW87559/Si5351/音频轨模型。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：原理图/源码核对摘要

## 未覆盖项

- 实机验证 NOT RUN：无 Voice Pyramid + AtomS3R 实物，无法测量总线电平、供电轨或复现作者固件。
- 虚拟设备验证 NOT RUN：Device Service 的 `atoms3r` profile 不含 Voice Pyramid 底座或 STM32/ES8311/ES7210/AW87559/Si5351/音频轨模型，无法执行该路径。
- 作者固件 I2C 初始化配置、每地址探测原始错误码、reset reason/panic 尚未提供，因此全 NAK 的直接根因未定位。

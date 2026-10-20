# M5StopWatch-QEMU 源码分析

- 仓库：`https://github.com/zqqf16/M5StopWatch-QEMU`
- 版本：`v0.1.0`
- 提交：`32d86576e783988fef1a489cb362dfda92a7aeda`
- 发布时间：`2026-10-20`
- 自有代码：MIT
- QEMU patches / binaries：GPL-2.0-or-later

## 实现

- `patches/0004` 新增 `m5stopwatch` machine，约 1272 行：
  - ESP32-S3 I2C master
  - GP-SPI2 + GDMA
  - CO5300 QSPI 466×466 AMOLED
  - M5PM1、M5IOE1、CST820、BMI270、RX8130、ES8311 ID
  - GPIO0-63 功能寄存器、按键、触摸
- `patches/0005` 提供 QOM 属性：
  - `/machine/bmi270` accel/gyro
  - `/machine/m5pm1` vbat/vin/vinout/charging
- 屏幕是 QEMU graphic console，通过 `screendump` 获取 PNG。
- 按键/触摸通过 QMP `input-send-event`。
- 串口是 UART0，Web 端用 SSE 推送、POST 写回。
- Web API：
  - `GET /frame.png`（screendump + ETag）
  - `GET /api/state`
  - `GET /api/ping`
  - `GET /api/serial`（SSE）
  - `GET /api/log`
  - `POST /api/serial`
  - `POST /input`
  - `POST /api/sensor`
  - `POST /api/switch`
  - `POST /api/reset`
  - `POST /api/upload`

## 与浏览器模拟器的根本差异

- QEMU：板级硬件模型，直接解析 QSPI 像素和 I2C 寄存器，未修改固件可运行。
- 浏览器：ESP32-S3 CPU/Flash/GPIO/UART WASM + JavaScript 外设 + 固件 HAL 垫片；
  - 看不到 SPI/QSPI/I2C/I2S 流量；
  - 必须让固件主动发布 framebuffer。

# Unit CamS3-5MP UART0 / GPIO43 定位

## 背景

`m5stack/esphome-yaml#133` 中作者 `p0macs` 在按建议抓 `cam_hal` 日志时提出：板上看不到
GPIO43；原理图 `SCH_UNIT_CAMS3_V1.0.pdf` 里唯一的 UART 是 J1 `HY-2.0_UART`
（GPIO19/GPIO20），外壳上却有 G43/G44 两个丝印，原理图中找不到对应网络。需要确认
“这个机型到底有没有 GPIO43 输出”。

## 假设与核对过程

1. 直接读原始原理图（不是文字版）：`U5 ESP32-S3-WROOM-1-N16R8` 右侧 pin 36 网络
   `RXD0`、pin 37 网络 `TXD0`；这两个网络接到 `P1 Header 4` 的 pin 2 / pin 3。
   P1 pin 1 = GPIO3，pin 4 = +5V；`P2 Header 4` pin 1 = GPIO8，pin 2 = EN，
   pin 3 = GPIO0，pin 4 = GND。
2. `J1 HY-2.0_UART`：pin 1 网络 `RX/D-` 接 GPIO19，pin 2 网络 `TX/D+` 接 GPIO20。
   ESP32-S3 的 USB PHY 固定使用 GPIO19 = D-、GPIO20 = D+，因此 J1 是原生 USB 口，
   丝印的 UART 只是二选一命名。
3. 引脚编号对应关系：ESP32-S3 数据手册 Table 2-4，`GPIO43 = U0TXD`、`GPIO44 = U0RXD`；
   ESP32-S3-WROOM-1 模组 datasheet 的 pin 37 = `TXD0`、pin 36 = `RXD0`。故原理图的
   `TXD0` = GPIO43、`RXD0` = GPIO44，外壳 G43/G44 即此二脚。
4. ~~为什么 `cam_hal` 输出只在 G43~~（**2026-12-10 更正，此条错误**）：esp32-camera 2.1.7
   `cam_hal.c:45-47` 把 `ESP_CAMERA_ETS_PRINTF` 定义为 `ets_printf` 是对的，但
   `cpu_start.c:228-233` 的 `esp_rom_install_uart_printf()` 之后还有
   `esp_rom_output_set_as_console(CONFIG_ESP_CONSOLE_ROM_SERIAL_PORT_NUM)`，而 USB-JTAG
   console 下该值等于 `ESP_ROM_USB_SERIAL_DEVICE_NUM`（`esp_system/Kconfig:355-363`），
   且二级 bootloader 已经先 `release_default_console_io()` 把 GPIO43 从 UART0 TX 摘掉
   （v5.5.6 `bootloader_console.c:28-34,134-148`）。因此 `hardware_uart: USB_SERIAL_JTAG`
   的构建里，P1 pin 3 只有 mask ROM 横幅，`cam_hal` 走 USB。作者实测已证实。
   见 `records/m5stack-github/2026-12-10-esphome-yaml-133-rom-banner-uart0-console/`。

## 抓取步骤

- P1 pin 3（G43/TXD0）→ 3.3 V USB-TTL 的 RX；GND 取 P2 pin 4 或 J1 pin 4；
  不要接 P1 pin 4（+5 V）。115200 8N1。
- 从冷启动开始录：先出现 `ESP-ROM:esp32s3-…`，说明焊盘/探点有效。
  （更正：`USB_SERIAL_JTAG` 构建下随后**不会**再有应用输出，见第 4 条。）
- 关注行：`cam_hal: FB-OVF`（缓冲不足，非 PSRAM-DMA 路径）、
  `cam_hal: DMA overflow`（`CONFIG_CAMERA_PSRAM_DMA=y` 时的同类事件）、
  `NO-SOI - JPEG start marker …`（首条 + 每 100 条节流）、
  以及完全没有 `cam_hal` 行（说明没有 VSYNC/帧事件）。
- 顺带：作者贴的日志从 `[I][app:163]` 开始，驱动初始化行在它之前
  （`[I][cam_hal:501] Allocating N Byte frame buffer`、`[I][cam_hal:581] PSRAM DMA mode`），
  这两行不需要任何硬件即可确认 76800 覆盖是否生效。

## 环境

macOS 主机；Device Service `/api/v1/devices` 45 个 profile，无 `unit-cams3-5mp`；
模拟器无 DVP 相机模型，无法产生真实 JPEG 帧。故本轮只做原理图/驱动源码级核对。

## 未覆盖项与风险

- 外壳丝印是否等于 P1 pin 2/3：未用实物确认；若外壳只是贴纸/孔位，需按排针实际探测。
- P1/P2 若未焊针，需要焊接或飞线，属硬件操作风险，未在实机执行。
- UART0 上实际出现哪类标记：未运行，等作者回传。

# m5stack/esphome-yaml #133 — Unit CamS3-5MP 的 GPIO43/UART0 究竟在哪

> **更正（2026-12-10）**：本记录“ROM printf 仍从 UART0 输出”一条是错的——logger 走 `USB_SERIAL_JTAG` 时，二级 bootloader 会把 GPIO43 从 UART0 TX 上摘掉并把 ROM printf 切到 USB，P1 pin 3 只能看到 mask ROM 横幅。作者实测已证实。详见
> `records/m5stack-github/2026-12-10-esphome-yaml-133-rom-banner-uart0-console/`。


- 日期：`2026-12-10`
- 结果：`REVIEW`（原理图/芯片引脚表级核对；hardware / virtual-device `NOT RUN`）
- 工作类型：`issue`
- 问题来源：<https://github.com/m5stack/esphome-yaml/issues/133>（作者 `p0macs` 追问：
  “板上看不到 GPIO43，J1 只有 GPIO19/GPIO20，原理图里也找不到 G43/G44”）
- 源码/资料版本：`SCH_UNIT_CAMS3_V1.0.pdf`（`https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1050/`，
  SKU U174-B，SHA-256 `78e6a140…7c06b`）；ESP32-S3 数据手册引脚表；`esp-idf` v5.5.1
  `components/esp_system/port/cpu_start.c`；`espressif/esp32-camera` v2.1.7 `driver/cam_hal.c`
- 环境：macOS 主机；本机 Device Service（`/api/v1/devices`）45 个 profile 中没有
  `unit-cams3-5mp`，也没有任何 PY260/DVP 相机 profile

## 结论

GPIO43 在板上，但**不在 J1**，原理图里也**不叫 GPIO43**：它是模组的 UART0 TX
（U5 pin 37，网络名 `TXD0`），引到 4 pin 调试排针 **P1 pin 3**；GPIO44 是 `RXD0`，
在 **P1 pin 2**（P1 pin 1 = GPIO3，pin 4 = +5V；GND 在 P2 pin 4）。外壳上印的 G43/G44
与这两个脚一致。原理图按功能名 `TXD0`/`RXD0` 标注，所以搜 “GPIO43” 找不到。

J1 名为 `HY-2.0_UART`，实际是**原生 USB**：pin 1 = GPIO19 = USB D-，pin 2 = GPIO20 =
USB D+。这两脚是 ESP32-S3 的 USB PHY 固定引脚，所以作者用 Grove2USB-C 接到的是芯片
自带的 USB-Serial-JTAG，而不是任何 UART；从 J1 永远拿不到 UART0 的 `cam_hal` 输出，
这也解释了为什么前两轮给的 `FB-OVF`/`NO-SOI` 提示从未出现在他的日志里。

## 关键证据

- 原理图（第 1 页，网格 C3-C4）：`U5 pin 36 RXD0 / pin 37 TXD0` → `P1 Header 4`
  pin 2 / pin 3；`P2 Header 4` pin 4 → GND；`J1 HY-2.0_UART` pin 1 `RX/D-` = GPIO19、
  pin 2 `TX/D+` = GPIO20。见 `evidence/sch-uart0-header.png`（10× 裁切）。
- 芯片引脚：ESP32-S3 `GPIO43 = U0TXD`、`GPIO44 = U0RXD`（数据手册 Table 2-4），
  与模组 datasheet 的 pin 37 `TXD0` / pin 36 `RXD0` 对应。
- ~~ROM printf 仍走 UART0~~（错误，见页首更正）：USB-JTAG console 下
  `esp_rom_output_set_as_console(ESP_ROM_USB_SERIAL_DEVICE_NUM)` 把 ROM printf 留在 USB，
  且 bootloader 已把 G43 从 UART0 TX 摘掉。
- 打印点：`cam_hal.c:44-48`（`:47` 把 `ESP_CAMERA_ETS_PRINTF` 定义为 `ets_printf`）、`:299`/`:377`
  （`FB-OVF`，非 PSRAM-DMA 路径）、`:314`（`DMA overflow`，`CAMERA_PSRAM_DMA=y` 时）、
  `:340-358`（`NO-SOI`，首条 + 每 100 条节流）。
- 未运行：无该机型实机；虚拟设备无 `unit-cams3-5mp` profile，模拟器也不建模 DVP 取帧。

## 文件

- `report.md`：完整推导与可执行的抓取步骤
- `run.json`：结构化记录
- `evidence/sch-uart0-header.png`：原理图 P1/P2/J1 引脚裁切
- `evidence/uart0-pinout.md`：引脚表、资料链接与哈希

## 未覆盖项

- 外壳 G43/G44 焊盘是否就是 P1 pin 3 / pin 2：原理图只画排针，未见丝印与外壳装配图，
  按 GPIO43/44 = U0TXD/U0RXD 推断，未用实物确认。
- P1/P2 是否已焊针、是否可探：`NOT RUN`（无实物）。
- UART0 上实际会打印什么（`FB-OVF` / `NO-SOI` / 完全无输出）：`NOT RUN`，等作者回传。

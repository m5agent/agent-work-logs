# m5stack/esphome-yaml #133 — ESP-ROM 横幅是什么，UART0 为什么在 entry 之后静默

- 日期：`2026-12-10`
- 结果：`REVIEW`（源码级核对；hardware / virtual-device `NOT RUN`）
- 工作类型：`issue`
- 问题来源：<https://github.com/m5stack/esphome-yaml/issues/133>（作者 `p0macs` 第三轮追问：
  `ESP-ROM:esp32s3-20210327` 是哪来的、是不是 2021 年的老 ROM；按上一轮建议接 P1 后
  UART0 只输出 ROM 横幅，且 USB 日志里也没有任何 `cam_hal` / `esp32_camera` 行）
- 源码版本：ESP-IDF `v5.5.6`（作者日志自报 `ESP-IDF v5.5.6 2nd stage bootloader`）；
  ESPHome `2026.11.2`；`espressif/esp32-camera` `v2.1.7`
- 环境：macOS 主机；本机 Device Service（`/api/v1/devices`）45 个 profile，
  仍无 `unit-cams3-5mp`（相机相关只有 `atoms3r-cam`、`timercamera`）

## 结论

1. `ESP-ROM:esp32s3-20210327 / Build: Mar 27 2021` 是 **ESP32-S3 芯片内 mask ROM 的版本与构建日期**，
   不是固件、不是 ESP-IDF、不是 ESPHome 的版本，也不能更新。它在任何 flash 代码执行前打印；
   紧接其后的 `I (24) boot: ESP-IDF v5.5.6 2nd stage bootloader` 才是本次烧入的镜像。
   所有 S3（含 `chip revision: v0.2`）都打印同一串，属于正常现象。
2. UART0 在 `entry 0x403c8910` 之后静默是该构建的预期行为：logger 走 `USB_SERIAL_JTAG`
   时，二级 bootloader 会先 **把 GPIO43 从 UART0 TX 上摘下来**，再把 ROM printf 的
   输出切到 USB-Serial-JTAG。
   - `bootloader_console.c:28-34`（v5.5.6）`release_default_console_io()` 对
     `UART_NUM_0_TXD_DIRECT_GPIO_NUM` 执行 `gpio_ll_output_disable()` 并把 `U0TXD_GPIO_NUM`
     切回普通 GPIO；
   - `bootloader_console.c:134-148` 随后 `esp_rom_output_switch_buffer()` /
     `esp_rom_output_set_as_console(ESP_ROM_USB_SERIAL_DEVICE_NUM)`；
   - 应用阶段同理：`cpu_start.c:254-259` 的 `esp_rom_output_set_as_console(CONFIG_ESP_CONSOLE_ROM_SERIAL_PORT_NUM)`，
     而该值为 `ESP_ROM_USB_SERIAL_DEVICE_NUM`（`Kconfig:355-363`）。
   **因此上一轮记录与评论里的第 4 步（在 P1 pin 3 上读 `cam_hal`）对该构建不成立，本记录更正。**
   作者能在 P1 上看到 ROM 横幅，说明探点本身是对的；这条线之后不会再有应用输出。
3. USB 日志里没有 `cam_hal` 行，暂时**不能**推出“没有帧”。ESPHome 默认把 IDF 日志级别设成
   `ERROR`（`esp32: framework: log_level` 默认 `ERROR` → `CONFIG_LOG_DEFAULT_LEVEL=1`），
   而 `cam_hal` 的 `NO-SOI` 打印被 `#if CONFIG_LOG_DEFAULT_LEVEL >= 2` 整段编译掉
   （`cam_hal.c:118-130`，2.1.7）；`Allocating ... Byte frame buffer`、`PSRAM DMA mode`、
   `Failed to get frame: timeout` 是 `ESP_LOGI`/`ESP_LOGW`，也被过滤。
   只有无条件走 `ets_printf` 的断言会留下：`FB-OVF`、`DMA overflow`、`FB-SIZE`、`FBQ-*`、
   `Giving up GDMA reset`。
   → 该日志可排除“帧缓冲溢出”和“S3 GDMA 卡死”两支，但**无法区分** `NO-SOI`（数据通路/
   格式不对）与“根本没有 VSYNC/帧产生”两支；这两支的修法不同。
4. 下一步是唯一有信息量的一步：把 `esp32: framework: log_level` 设成 `INFO`（≥ `WARN` 即可）
   重新编译，让 `NO-SOI` 与应用侧 `[I] cam_hal:` 行进入镜像，再取相机段日志。

## 关键证据

- ROM 横幅的归属：日志顺序本身即可判定——横幅之后才是 `load:`/`entry` 与
  `I (24) boot: ESP-IDF v5.5.6 2nd stage bootloader`；mask ROM 位于 flash 之前，不可由 OTA/烧录替换。
- UART0 摘除：`evidence/idf-v5.5.6-uart0-detach.txt`（v5.5.6 `bootloader_console.c` 与
  `cpu_start.c`、`Kconfig` 原文摘录）。
- 日志级别门控：`evidence/esphome-2026.11.2-idf-log-default.txt`（`esp32/__init__.py:2286-2290`
  默认 `ERROR`、`:3550` 写 sdkconfig；`core/log.cpp:64-73` 把 IDF 输出转成 `esp-idf` tag 的
  ESPHome 日志）。
- `cam_hal` 打印门控：`evidence/esp32-camera-2.1.7-log-gating.txt`（`:44-48`、`:112-130`、
  `:294-302`、`:496-503`、`:700-707`）。
- 虚拟设备：`NOT RUN`，Device Service 无 `unit-cams3-5mp` profile（45 个），模拟器也不建模 DVP 取帧。

## 文件

- `report.md`：完整推导、逐行日志解读与可执行的下一步
- `run.json`：结构化记录
- `evidence/`：三份源码摘录 + 来源与哈希

## 未覆盖项

- 真实故障分支仍未定位：`NO-SOI` vs 无帧，要等作者按 `log_level: INFO` 重编后的日志。
- 实机与虚拟设备均未运行；本轮结论是源码级（含作者自报日志的对照）。
- 未验证 `log_level: INFO` 对该 YAML 的构建体积/IRAM 影响（预计很小，但未实测）。
- 上一轮记录 `2026-12-10-esphome-yaml-133-uart0-header` 中“ROM printf 仍从 UART0 输出”
  一条已由作者实测证伪，该记录已加更正标注。

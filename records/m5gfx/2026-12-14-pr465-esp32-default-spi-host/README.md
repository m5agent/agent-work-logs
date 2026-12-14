# M5GFX #465 ESP32 在 VSPI_HOST 缺失时的默认 SPI host

- 日期：`2026-12-14`
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/M5GFX/pull/465>
- 源码版本：`m5stack/M5GFX @ 3ad8c56b2d5e4fbc2a7ea3e0777412e360c68a79`（PR head），base `67464f75f50345516b893a9d064c257acf219731`（develop）
- 环境：macOS arm64；ESP-IDF `v6.1`（`fff9895c82d7`，xtensa-esp-elf 15.2.0）；Arduino-ESP32 3.3.13（ESP-IDF 5.5）；本机 Device Service 的 `atom-echo` profile（`esp32sim` 运行时）；无实机

## 结论

修复成立，未发现阻塞合并的问题。

ESP-IDF 6.1 的 ESP32 编译命令把通用头目录 `esp_hal_gpspi/include` 放在
`esp_hal_gpspi/esp32/include` 之前，`hal/spi_types.h` 解析到通用版本，`VSPI_HOST` /
`HSPI_HOST` 未定义；旧代码的第二个分支 `#elif defined (SPI3_HOST)` 又因为 `SPI3_HOST`
是 enum 值而不是宏，恒为假，于是 `default_spi_host` 与 `Bus_SPI::config_t::spi_host`
都退回 `SPI2_HOST`。PR 改为在 `ESP_IDF_VERSION_MAJOR >= 5` 时选择 `SPI3_HOST`，并在
`common.inl` 显式包含 `<esp_idf_version.h>`。

用 ESP-IDF 6.1 分别构建 develop 与 PR head 的同一探针，在虚拟 `atom-echo`（ESP32-PICO-D4）
上运行：develop 默认 host 为 SPI2（1），引脚走 HSPI IO_MUX（`sclk14=256 mosi13=256 miso12=256`）；
PR head 默认 host 为 SPI3（2），引脚走 VSPI 信号（`sclk14=63 mosi13=65 miso12=64`）。
这与作者在 Arduino-ESP32 4.0.0 实机上的寄存器观测一致。

该问题不只影响 Arduino-ESP32：纯 ESP-IDF 6.1 构建同样解析到通用头，develop 的默认 host
也是 SPI2；PR 让 ESP32 + IDF 6.x 回到历史默认（VSPI/SPI3）。ESP32 以外的目标不在该分支内，
`VSPI_HOST` 正常定义的 IDF 4.x/5.x 路径不变。

证据等级：`virtual-device validation`（esp32sim，ESP-IDF 6.1 镜像）
＋ `code-level verification`（预处理常量、编译期断言、上游补丁一致性）。

## 关键证据

- 虚拟设备 A/B（同一 app、同一 device profile，仅换库版本）：
  - develop：`M5GFX465 host_normal=1 host_shadow=1` / `bus_host=1 init=1 sclk14=256 mosi13=256 miso12=256`
  - PR head：`M5GFX465 host_normal=2 host_shadow=2` / `bus_host=2 init=1 sclk14=63 mosi13=65 miso12=64`
- 预处理 `lgfx_v1_platforms.cpp`（真正含 `common.inl` 的库 TU）：
  develop `default_spi_host = SPI2_HOST`，head `default_spi_host = SPI3_HOST`。
- 编译期断言（IDF 6.1，`Bus_SPI::config_t{}.spi_host`）：develop = 1（断言 2 时编译失败），
  head = 2；模拟 `VSPI_HOST` 缺失时 develop 仍为 1、head 为 2。
- Arduino-ESP32 3.3.13（IDF 5.5）：正常头下两版均为 SPI3；用 `#undef VSPI_HOST` 模拟缺失时
  只有 head 变为 SPI3，develop 为 SPI2，说明同一判断在 Arduino 工具链下行为一致。
- PR head 的 CI 37/37 通过（含 `esp32:esp32:esp32 (4.0.0)`、`esp32 (IDF 6.0.2)` 的构建）。
- 补丁与上游 `lovyan03/LovyanGFX#1036` 对这两个文件的 diff 内容一致（仅 git index 缩写不同）。

## 文件

- `report.md`：完整报告、构建/运行命令与影响面
- `run.json`：结构化记录
- `evidence/`：构建日志摘要、预处理输出、串口日志、会话元数据、PR diff
- `code/idf/`：ESP-IDF 6.1 探针工程与构建脚本
- `code/arduino/`：Arduino-ESP32 编译期 A/B sketch

## 未覆盖项

- 实机：`NOT RUN`（无 ESP32 实机；运行在 `esp32sim` 虚拟设备上）。
- Arduino-ESP32 4.0.0 运行时：`NOT RUN`（本机 arduino-cli 仅有 3.3.13/IDF 5.5，4.0.0 未安装；
  CI 只构建不运行）。作者报告其 4.0.0 实机寄存器结果，本记录未复现该工具链的运行时。
- 真实面板/显示链路：`NOT RUN`（探针只做 `Bus_SPI::init()` 与 GPIO matrix 寄存器读取，
  未接面板、未跑 `display.init()`/写帧）。
- 其他 IDF 6.x 小版本（6.0/6.2）与其他目标：`NOT RUN`（仅 esp32 + IDF 6.1；6.0.2 只有 CI 构建）。
- 上游 `LovyanGFX#1036` 未合并，合并节奏不在本记录范围。

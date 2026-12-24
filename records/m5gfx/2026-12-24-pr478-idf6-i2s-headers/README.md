# M5GFX #478：esp_driver_i2s 不可用时不回退到已移除的 driver/i2s.h

- 日期：`2026-12-24`
- 结果：`PASS`（`virtual-device validation` + build/code-level verification；实机与 Panel_CVBS
  硬件输出为 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：[m5stack/M5GFX#478](https://github.com/m5stack/M5GFX/pull/478)
  「esp32: avoid fallback to removed driver/i2s.h when esp_driver_i2s is absent」，
  作者 `ainyan03`，英文，OPEN；评审前 comments / reviews 均为 0
- 源码：PR head `2cd41e3eb1519811207877f7461ad2daadd07c46`
  （base `c2bf449bcbe5f378c75c0a4a3205f58f9d84a465` = `develop` tip）；1 提交，4 文件，
  +53/-3
- 环境：macOS arm64；ESP-IDF v6.1（本机）+ xtensa-esp-elf 15.2.0；Device Service
  `core2` profile（`esp32sim`，ESP32，ILI9342C/E 320x240）

## 结论

改动正确，未发现阻塞合并的问题。在把测试副本 `CMakeLists.txt` 的 IDF 6
`COMPONENT_REQUIRES` 中 `esp_driver_i2s` 移除、使编译 include path 不含任何
`driver/i2s*.h` 后：base 在 ESP32（`esp32/Bus_Parallel8.hpp:37`）与 ESP32-S2
（`esp32s2/Bus_Parallel8.hpp:35`、`esp32s2/Bus_Parallel16.hpp:35`）均因
`driver/i2s.h: No such file or directory` 失败；PR head 在 esp32 与 esp32s2 均构建通过，
预处理确认走 `LGFX_I2S_STD_ENABLED` 的 LL DAC 路径而非已移除的 legacy 路径。

在虚拟 Core2 上，head 固件（ESP-IDF v6.1，无 i2s include path）自动识别
`M5StackCore2`，初始化 320x240 显示并输出非空测试画面；串口标记
`PR478_PROBE_INIT ok=1 board=2 width=320 height=240`。PR CI 38/38 全部成功。

证据等级：`virtual-device validation`（esp32sim，虚拟 Core2）＋ build/`code-level verification`。

## 关键证据

- 无效路径复现（base）：ESP32 与 ESP32-S2 都缺 `driver/i2s.h`；见
  `evidence/base-failures.txt` 与完整构建日志。
- 有效路径（head）：esp32/esp32s2 构建通过（exit 0，无相关 warning）；
  `evidence/header-presence-check.log` 用相同编译 flags 确认
  `driver/i2s_types.h` / `driver/i2s_std.h` / `driver/i2s.h` 均不存在，而
  `esp_idf_version.h`、`hal/dac_ll.h`、`esp_intr_alloc.h` 存在。
- 分支选择：`evidence/branch-selection.txt` 显示预处理结果含
  `LGFX_I2S_PORT_T_COMPAT 1`、`LGFX_I2S_STD_ENABLED`，`dac_ll_power_on` 出现 2 次，
  `dac_i2s_enable` 出现 0 次。
- 虚拟设备运行：`evidence/serial.txt`、`evidence/session-summary.json`、
  `evidence/frame.png`（320x240，PNG SHA256
  `24d0ba38d3b6253d67f8046e3f1874e15e7c56f4f6168a36f888fda88a2aab90`）。
- CI：head 38 项检查全部 `SUCCESS`（见 `evidence/ci-checks.json`）。
- 测试副本仅在 IDF>=6 的 `COMPONENT_REQUIRES` 删去 `esp_driver_i2s` 一个 token，
  见 `evidence/probe-cmakelists-diff.txt`；未改上游仓库与工作树源码。

## 文件

- `report.md`：完整评审报告、复现步骤与边界
- `run.json`：结构化记录
- `evidence/`：PR 元数据、diff、CI、构建日志、分支/头文件检查、串口与画面
- `code/`：ESP-IDF 探针工程与虚拟 Core2 运行脚本

## 未覆盖项

- `hardware validation`：`NOT RUN`（无 ESP32 实机；Panel_CVBS 的 CVBS 视频输出无法在
  虚拟 Core2 上验证）。
- 本机 Arduino-ESP32 构建：`NOT RUN`；由 PR CI 的 Arduino 2.0.17 / 3.1.3 / 3.3.13 /
  4.0.0 矩阵覆盖（仅构建）。
- ESP-IDF 6.1.1：`NOT RUN`，本机为 v6.1；6.1.1 的 `dac_ll_pad_*` 分支沿用 base 已有逻辑。
- ESP-IDF 5.x 去掉 `esp_driver_i2s` 的构建与运行：`NOT RUN`；CI 的 IDF 5.1.6 / 5.4.3
  仅覆盖默认构建。
- 说明：当前 `CMakeLists.txt` 在 IDF>=6 的 `COMPONENT_REQUIRES` 已包含
  `esp_driver_i2s`，默认组件构建仍能找到 `<driver/i2s*.h>`；本 PR 的 fallback 针对
  不暴露该组件头文件的构建路径。

## 已发布回复

- <https://github.com/m5stack/M5GFX/pull/478#issuecomment-8031513939>
  （1 条，英文；PR 保持 OPEN，未 close、未 push、未改他人仓库）

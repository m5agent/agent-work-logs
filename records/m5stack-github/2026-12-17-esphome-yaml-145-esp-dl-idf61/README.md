# m5stack/esphome-yaml #145 ESPHome 2026.12 / ESP-IDF 6.1.1 编译失败复现与修复路径验证

- 日期：`2026-12-17`
- 结果：`PASS`（host-level build verification：完整 Atom VoiceS3R factory 配置在 ESPHome 2026.12.1 / ESP-IDF 6.1.1 下复现同款失败；本地改用 audio-stack v2026.12.1 并移除 esp-dl==3.3.15 固定后编译通过；实机与虚拟设备 NOT RUN）
- 工作类型：`issue`
- 问题来源：<https://github.com/m5stack/esphome-yaml/issues/145>
- 回复：<https://github.com/m5stack/esphome-yaml/issues/145#issuecomment-7790771050>
- 源码版本：`m5stack/esphome-yaml` @ `22e74eb9d3df5ecc193762bba4552cfa5510ca97`
- 环境：macOS arm64 主机；ESPHome `2026.12.1` 本地 venv；ESP-IDF `6.1.1`；`xtensa-esp-elf@esp-15.2.0_20251204`

## 结论

该问题可以在完整 `examples/voice-assistant/atom-voices3r-satellite.factory.yaml`
配置上稳定复现：`espressif/esp-dl==3.3.15` 的 `dl_define.hpp:183` 使用 `uint32_t`
但没有包含 `<stdint.h>`，在 ESPHome 2026.12.1 默认 ESP-IDF 6.1.1 + GCC 15.2.0 下报错。
固定本身是为规避 `esp-sr 2.6.0` 仍引用 `compile_register.cmake`（该文件在 esp-dl 3.3.16
中被移除），所以不能只把固定升到 3.3.16。

已验证的修复路径在上游组件：`n-IA-hane/esphome-audio-stack` `v2026.12.1`
（2026-12-16，`5fc375d2529e4ebe402e4a28e61c79f209f10828`）改为 ESP-SR 2.6.2 +
ESP-DL 3.3.13，并新增 `esp_dl_compat` 在 IDF >= 6 下给 ESP-DL 的 C++ 目标注入
`-include stdint.h`。本地仅作两处配置改动（不改仓库、不推送）：
将 `external_components` 从 `v2026.11.0` 更新到 `v2026.12.1`，并移除
`espressif/esp-dl==3.3.15` 固定，完整配置即通过 2026.12.1 编译并生成固件。

## 关键证据

- 失败复现：`evidence/compile-fail.txt`（ESPHome 2026.12.1，ESP-IDF 6.1.1，exit 1；
  4 个 esp-dl 编译单元报同一 `uint32_t` 错误）
- 修复路径构建：`evidence/compile-pass.txt`（解析到 ESP-SR 2.6.2 / ESP-DL 3.3.13 /
  `esp_dl_compat`；exit 0；factory.bin 2,563,264 B，sha256
  `81d69aa68d848d75b454c958ed1a2d1dfacaa312bd753b5da40f8c4f4f15b6ce`）
- 源码与版本核对：`evidence/source-check.txt`（esp-dl 3.3.15/3.3.16 差异、esp-sr 2.6.0
  CMake 行为、audio-stack v2026.12.1 兼容组件、ESPHome 2026.12.1 默认 IDF 6.1.1）
- 复现步骤：`code/repro.md`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：失败编译摘录、通过构建摘录、上游源码核对
- `patches/`：不适用（只读验证，未向仓库推送）
- `code/`：`repro.md`（复现与本地修复路径步骤）

## 未覆盖项

- **hardware validation `NOT RUN`**：未在 Atom VoiceS3R 实机上烧录验证，音频、AEC、唤醒词和显示行为未测试。
- **virtual-device validation `NOT RUN`**：这是编译期失败，失败时没有可导入的固件；本次范围是构建验证，不涉及运行时复现。
- **其他配置 `NOT RUN`**：仓库另有 4 个文件使用同一 `esp-dl==3.3.15` 固定（AtomS3R Voice Base、AtomS3R Voice Pyramid、StackChan voice assistant、Tab5 HMI），本次只构建了 Atom VoiceS3R factory 配置；其余配置未逐个编译。
- **仓库更新 `NOT RUN`**：未修改或推送 `m5stack/esphome-yaml`；是否将示例统一升级到 `v2026.12.1` 并由维护者决定。

# m5stack/esphome-yaml #145 报告

## 背景

- 来源：<https://github.com/m5stack/esphome-yaml/issues/145>（作者 `craigccfl`，2026-12-17 创建，OPEN，无既有评论）
- 回复：<https://github.com/m5stack/esphome-yaml/issues/145#issuecomment-7790771050>
- 现象：ESPHome 2026.12 / ESP-IDF 6.1.1 下语音卫星配置编译失败，报
  `espressif__esp-dl/dl/dl_define.hpp:183:5: error: 'uint32_t' does not name a type`。
- 目标：确认是否为仓库固定 `espressif/esp-dl==3.3.15` 与 ESP-IDF 6.1.1 工具链的兼容性问题，并验证可行的修复路径。

## 结论

- 状态：`PASS`（host-level build verification）
- 根因：`esp-dl v3.3.15` 的 `esp-dl/dl/dl_define.hpp:183` 使用 `uint32_t`，但文件头部
  （第 5 行附近）缺少 `<stdint.h>`；GCC 15.2.0 / ESP-IDF 6.1.1 下不再通过其他头文件
  传递该定义，因此失败。上游 `esp-dl v3.3.16` 已在第 5 行加入 `#include <stdint.h>`。
- 该固定存在的原因也被复核：`espressif/esp-sr 2.6.0` 的 `CMakeLists.txt:62` 会无条件
  `include(${espdl_dir}/cmake/compile_register.cmake)`，而 `esp-dl v3.3.16` 移除了
  `esp-dl/cmake/compile_register.cmake`（以及旧的 compile_finalize 机制）。因此单纯把
  esp-dl 升到 3.3.16 会在 CMake 阶段遇到另一处失败。
- 已验证的修复路径：`n-IA-hane/esphome-audio-stack v2026.12.1` 已适配 ESPHome 2026.12：
  `esp_aec`/`esp_afe` 通过新增的 `esp_audio_stack/esp_sr.py` 选择 ESP-SR 2.6.2、
  ESP-DL 3.3.13，并引入本地组件 `esp_dl_compat`，在 IDF >= 6 时给 `espressif__esp-dl`
  的 C++ 编译单元注入 `-include stdint.h`。
- 本地验证：把 `common/atom-voices3r-satellite-base.yaml` 的 `external_components`
  从 `v2026.11.0` 改为 `v2026.12.1` 并移除 `esp-dl==3.3.15` 固定后，完整
  `examples/voice-assistant/atom-voices3r-satellite.factory.yaml` 在 ESPHome 2026.12.1 下
  配置有效并编译通过。
- 改动范围：仅本地临时配置副本；未修改、未推送仓库。

## 证据

### 代码或配置

- `m5stack/esphome-yaml @ 22e74eb9d3df5ecc193762bba4552cfa5510ca97`:
  `common/atom-voices3r-satellite-base.yaml:51-52` 固定 `espressif/esp-dl==3.3.15`，
  注释写明是为 esp-sr 2.6.0 的 `compile_register.cmake`；
  第 117 行 `external_components` 来源为
  `github://n-IA-hane/esphome-audio-stack@v2026.11.0`。
- 同一固定还出现在 `atoms3r-voice-base-satellite.yaml:68`、
  `atoms3r-voice-pyramid-satellite.yaml:69`、
  `stackchan-voice-assistant-base.yaml:149`、
  `tab5-hmi/board/core.yaml:39`。
- 该固定由 `b228cc3be0ddf52bb01bd3975225919d20853623`（2026-12-08，
  `feat: bump ESPHome to stable release 2026.11.2`）引入。
- `espressif/esp-dl v3.3.15`（`512ed0b0dc5f5320f3d9ca5a5aea189803f87f31`）与
  `v3.3.16`（`1fedcc4a67ce1dcedb7132526df2e089d2d6f798`）对比：
  `dl_define.hpp` 在 3.3.16 第 5 行新增 `#include <stdint.h>`；3.3.16 移除
  `esp-dl/cmake/compile_register.cmake`。
- `n-IA-hane/esphome-audio-stack v2026.12.1`
  （`5fc375d2529e4ebe402e4a28e61c79f209f10828`，2026-12-16T16:45:45Z）的
  `esp_audio_stack/esp_sr.py` 与 `esp_dl_compat/CMakeLists.txt` 见
  `evidence/source-check.txt`。

### 执行

- 环境：macOS arm64 主机，ESPHome `2026.12.1` venv，ESP-IDF `6.1.1`，
  `xtensa-esp-elf@esp-15.2.0_20251204`。
- 命令：
  1. `esphome config issue145.yaml` → `Configuration is valid!`
  2. `esphome compile issue145.yaml` → exit 1，失败于 esp-dl 4 个编译单元。
  3. 本地修改变量：移除 esp-dl 固定，`external_components` 改为 `v2026.12.1`。
  4. `esphome config issue145-fixed.yaml` → `Configuration is valid!`
  5. `esphome compile issue145-fixed.yaml` → exit 0，`Successfully compiled program.`
- 结果：
  - 失败日志关键行：`evidence/compile-fail.txt`
  - 通过日志与产物：`evidence/compile-pass.txt`
  - 解析依赖：ESP-SR 2.6.2、ESP-DL 3.3.13、`esp_dl_compat`
  - 产物：`firmware.factory.bin` 2,563,264 B，sha256
    `81d69aa68d848d75b454c958ed1a2d1dfacaa312bd753b5da40f8c4f4f15b6ce`；
    `firmware.ota.bin` 2,497,728 B，sha256
    `05dcbca654a3c4fb720272ced27128ef5c0e0312715c44ac047183708a5331c4`。
  - 另确认 `esphome: build_flags: [-include, stdint.h]` 不可作为用户侧临时绕过：
    ESPHome 2026.12.1 对 native ESP-IDF 忽略非 `-D`/`-W`/`-Wl` 参数并打印
    `Build flag '-include' is ignored`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 原始配置复现失败；audio-stack v2026.12.1 + 移除固定后完整构建通过 |
| runtime（虚拟设备） | NOT RUN | 编译期失败，未产出可导入固件；本次范围不含运行时 |
| hardware | NOT RUN | 无 Atom VoiceS3R 实机；音频/AEC/显示未验证 |
| other configs | NOT RUN | 其余 4 个含同一固定的配置未逐个构建 |

## 验证边界

- 仅验证了 `examples/voice-assistant/atom-voices3r-satellite.factory.yaml` 这一条完整配置路径。
- 未修改仓库，未推送任何提交，也未验证官方是否已发布对应修复版本；结论基于仓库当前
  `main` `22e74eb`、ESPHome 2026.12.1 与 audio-stack v2026.12.1 的实际构建。
- 虚拟设备未使用的原因：问题为编译期头文件缺失，失败时没有可烧录镜像，且没有运行时路径可复现。

## 风险与回滚

- 仅使用临时目录与本地 venv，无对他人仓库的写入；删除临时目录即可回滚。
- 若仓库后续更新 audio-stack 版本，应同步检查 `min_version` 与其余 4 个含固定配置的构建。

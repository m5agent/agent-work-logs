# M5Unified #477 SDL 触摸按钮与键盘按键合并修复复核

- 日期：`2026-12-22`
- 结果：`PASS`（host-level test + code-level verification；virtual-device validation 与 hardware validation NOT RUN）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Unified/pull/477（作者 `ainyan03`，英文，复核时 OPEN、0 条评论/0 条 review）
- 源码版本：`m5stack/M5Unified` PR head `240f88637116855a904975f5c95c3589ba18772f`，base/develop `f4a00e465f6e5f8db8609721159107ef08c2a68b`；配套 `m5stack/M5GFX` `33fecf64ebaf1fbc3887e162f3626acbdb15e335`
- 环境：macOS 26.5.1 arm64；Apple clang 21.0.0；SDL 2.32.72；Device Service 实时列表 45 个 profile（含 `corep4x` 480x480、`core2` 320x240）

## 结论

未发现阻塞问题。PR 只修改 `src/M5Unified.hpp`（+1，新增 `_touch_button_rawstate` 成员）与 `src/M5Unified.inl`（+27/-11），改动与描述一致：

1. `M5UNIFIED_PC_BUILD` 分支的键盘/GPIO 按键合并由 `btn_rawstate_bits = ...` 改为 `|=`，不再覆盖触摸按钮位。基线二进制在 Core2 与 CoreP4X 上触摸底栏 A/B/C 完全无反应；PR head 下 A/B/C 均正常触发与抬起复位。
2. 触摸按钮位在合并键盘前记录到 `_touch_button_rawstate`，移动触摸只对上一帧由触摸按下的同一按钮位保持，不再读取 `BtnA/B/C.isPressed()` 造成键盘/其他触摸的连带锁定。中间实验版（仅把 `=` 改为 `|=`）在按住键盘 A 并触摸 B 时，松开键盘 A 后 A 仍保持按下；从 C 滑到 A 会同时锁住 A 和 C；PR head 均不再发生。
3. 对 `raw.x` 增加 `0 <= x < tb_w` 与 `idx 0..2` 边界检查。Core2 开启 400x400 SDL 外框后，点击外框产生的 raw x=-20 / 320 / 340 在 PR head 下不触发任何按钮且无 UBSan 报错；基线在 raw x=-20 处触发 `shift exponent -1 is negative`。面板内 B 键仍正常触发。
4. 同一按钮内移动触摸保持按下（C 区域 400→410 仍为 C=1），无回归。

## 关键证据

- 差异：`evidence/pr477.diff`（仅 `src/M5Unified.hpp` +1、`src/M5Unified.inl` +27/-11）。
- 主对照：`evidence/run-base_corep4x.txt`、`evidence/run-pr_corep4x.txt`、`evidence/run-mid_corep4x.txt`、`evidence/run-base_core2.txt`、`evidence/run-pr_core2.txt`。基线触摸按钮全部无效；仅改 `|=` 的中间实验出现按键连带锁定；PR head 全部符合预期。
- 边界与 UB：`evidence/run-base-frame-redacted.txt`（基线 UBSan `shift exponent -1 is negative`，绝对源码路径已脱敏为 `<repo-base>/`）与 `evidence/run-pr_frame.txt`（无 UBSan，外框点击不触发按钮，面板内 B 正常）。
- 源码检查：`evidence/source-check.txt`，`check_inl_sources.py` 输出 `OK`、`exit=0`。
- 环境与设备：`evidence/environment.txt`、`evidence/device-service-summary.txt`。
- CI 状态：`evidence/ci-checks.txt`（github.com 上 36 项检查全部 pass；本地未重跑 ESP32 矩阵）。
- M5GFX 说明：M5GFX develop `33fecf6` 的 SDL 尺寸表缺少 CoreP4X 分支（默认 320x240）；CoreP4X host 测试使用本地临时 480x480 覆盖，内容等同 M5GFX PR #473，见 `evidence/m5gfx-local-test-override-for-corep4x-sdl.patch`。Core2 在未修改的 M5GFX 上测试。
- 中间实验仅用于证明 `_touch_button_rawstate` 与移除 `isPressed()` 锁存的必要性，不是建议的上游修复：`evidence/intermediate-only-or-bits-experiment.patch`。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：PR diff、base/mid/PR 运行日志、边界 UBSan 日志、设备摘要、环境、CI 检查
- `code/sdl_touch_buttons_test.cpp`：可重建的 SDL 主机测试
- `code/build.sh`：构建脚本（macOS/Linux + SDL2）

## 未覆盖项

- **virtual-device validation：NOT RUN（不适用）**。本 PR 修改的合并逻辑位于 `#if defined (M5UNIFIED_PC_BUILD)`，只在主机 SDL 构建中编译；Device Service 的 `corep4x` / `core2` profile 走 esp32sim 的 ESP_PLATFORM 固件路径，不编译该分支，因此采用 host-level SDL 测试直接验证同一代码路径。
- **hardware validation：NOT RUN**。未使用实机 Core2 / CoreP4X；物理触摸条边界、装配方向与真实键盘/按键组合未验证。
- **多指触摸：NOT RUN**。SDL 后端只暴露单个鼠标触摸点，无法覆盖多指同时触摸的边界组合。
- **其它板卡：REVIEW**。Paper/Tab5/StamP4XHub 的 `tb_w` 值来自源码对照（540/720/720），未在主机 SDL 上运行（M5GFX SDL 尺寸/触摸几何与本 PR 无关，未全部搭建）。
- 未在本地重跑 ESP32/ESP-IDF CI 矩阵，仅记录 GitHub PR 检查全部 pass。

# M5Unified #477 SDL 触摸按钮与键盘按键合并修复复核报告

## 背景

- 来源：https://github.com/m5stack/M5Unified/pull/477，作者 `ainyan03`，英文标题 *SDL: preserve touch button bits when reading keyboard buttons*。
- 复核时状态：OPEN，0 条评论、0 条 review；PR head `240f88637116855a904975f5c95c3589ba18772f`，base/develop `f4a00e465f6e5f8db8609721159107ef08c2a68b`（base 已含 #475 的 CoreP4X 触摸按钮支持）。
- 现象或需求：在 `M5UNIFIED_PC_BUILD`（SDL）构建下，`M5Unified::update()` 先计算触摸条产生的 `btn_rawstate_bits`，随后键盘/GPIO 分支用 `btn_rawstate_bits = ...` 直接赋值，覆盖了触摸按钮位；同时旧逻辑用 `BtnA/B/C.isPressed()` 与 `btn_rawstate_bits` 处理移动触摸，容易让键盘或其它触摸输入连带锁住无关的触摸按钮，并对负的 `raw.x` 发生负位移 UB。
- 目标：只读复核 PR 是否修复上述问题且无回归，优先尝试运行时验证；不关闭 PR、不 push、不修改上游。

## 结论

- 状态：`PASS`（host-level test + code-level verification；virtual-device 与 hardware validation NOT RUN）。
- 根因确认：基线 SDL 构建中触摸按钮位被 `#if defined (M5UNIFIED_PC_BUILD)` 的赋值覆盖，实测触摸底栏 A/B/C 均不触发（即使没有按任何键盘键）。
- 改动范围：仅 `src/M5Unified.hpp`（+1，`_touch_button_rawstate` 成员，默认 0）与 `src/M5Unified.inl`（+27/-11），无无关改动。
- 关键判断：
  1. `|=` 合并保留触摸按钮位；键盘与触摸同时按下时两者都保持，松开键盘后触摸按钮仍在，松开触摸后复位。
  2. `_touch_button_rawstate` 在合并前记录触摸按钮位，移动触摸只对上一帧同一按钮索引保持；在触摸/无触摸/不支持板卡分支均正确清零。
  3. `raw.x` 与按钮索引边界检查阻止负位移 UB 和越界按钮位；面板内按钮行为不受影响。
  4. 同按钮内拖动保持按下；跨按钮拖动不会被锁存为两个按钮。

## 证据

### 代码或配置

```text
PR head 240f8863 vs base f4a00e46:
- src/M5Unified.hpp: +1  std::uint8_t _touch_button_rawstate = 0;
- src/M5Unified.inl: +27/-11
  * tb_w per board: 320 Core2/Tough/CoreS3/Chan, 540 Paper/S3, 480 CoreP4X, 720 StamP4XHub/Tab5/Tab5X
  * raw.x bounds: raw.y >= tb_y && raw.x >= 0 && raw.x < tb_w; idx = (raw.x * tb_k) >> 16; idx 0..2
  * moving touch gate: (_touch_button_rawstate & (1 << idx)) || !(det.state & mask_moving)
  * record/clear _touch_button_rawstate around touch button calculation
  * PC build: btn_rawstate_bits = ... -> |=
```

### 执行

- 环境：macOS 26.5.1 arm64（Darwin 25.5.0），Apple clang 21.0.0，SDL 2.32.72；M5Unified PR head `240f8863`、base `f4a00e46`、本地中间实验（仅将 PC 分支赋值改为 `|=`）；M5GFX develop `33fecf6`（CoreP4X 测试另加本地临时 480x480 SDL 尺寸覆盖，等同 M5GFX PR #473；Core2 用未修改 M5GFX）。
- 构建方式：将 M5Unified.cpp、M5GFX 全部源码与主机测试 `code/sdl_touch_buttons_test.cpp` 以 `-DBOARD_ID=2`（Core2）或 `-DBOARD_ID=31`（CoreP4X）编译链接为原生 SDL 程序；运行设置 `SDL_VIDEODRIVER=dummy`，通过 `SDL_PushEvent` / `SDL_WarpMouseInWindow` 注入键盘与鼠标触摸事件。
- 对照测试：
  - `run-base_corep4x.txt` vs `run-pr_corep4x.txt`：基线 touch_A/B/C 均 A=0/B=0/C=0；PR A=1 / B=1 / C=1。基线 combo_B_plus_keyA 为 A=1,B=0，PR 为 A=1,B=1；松开键盘 A 后 PR 为 A=0,B=1。
  - `run-mid_corep4x.txt`：仅改 `|=` 时 combo_B_plus_keyA 松开键盘后仍 A=1,B=1（键盘 A 粘住）；move_C_to_A 为 A=1,C=1；drag_into_B（键盘 A 按住，从上方拖入 B）为 A=1,B=1。PR 对应结果分别为 A=0,B=1、0/0/0、A=1,B=0。
  - `run-pr_core2.txt` / `run-base_core2.txt`：与 CoreP4X 相同的修复前后模式，Core2 使用未修改 M5GFX。
  - `run-base-frame-redacted.txt` / `run-pr_frame.txt`：Core2 加 `-DM5GFX_SHOW_FRAME`（400x400 外框，inner 40/80）并启用 `-fsanitize=undefined`。点击外框 raw=(320,225)/(340,225)/(-20,225)：PR 均不触发按钮、无 UBSan；基线在 raw=(-20,225) 报 `M5Unified.inl:3095:42 runtime error: shift exponent -1 is negative`。PR 下外框内面板 B=(160,225) 仍触发 B=1。
  - 同按钮内移动：C=(400,465)→(410,465) 时 C 保持 1。
- 源码检查：`check_inl_sources.py --hub src/M5Unified.cpp --root src --macro M5UNIFIED_IMPLEMENTATION` → `OK`。
- GitHub PR 检查：`gh pr checks 477` 36 项全部 pass（含 Arduino/ESP-IDF 多版本与 SourceCheck）。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 主机 SDL 原生编译 PR/base/mid 全部成功；source check OK；GitHub CI 36/36 pass |
| transport | NOT RUN | 不适用（主机 SDL 事件注入，无硬件/网络传输） |
| device_response | NOT RUN | 不适用（无实机/虚拟设备固件会话） |
| data_behavior | PASS | 主机 SDL 测试验证触摸 A/B/C、键盘组合、移动触摸、边界与 UBSan |
| visual_or_physical | NOT RUN | 未使用实机屏幕/触摸硬件 |

## 验证边界

- **未使用虚拟机验证的原因**：本 PR 仅在 `M5UNIFIED_PC_BUILD` 分支生效，Device Service 实时列表中的 45 个 profile（含 `corep4x` 与 `core2`）均运行 esp32sim 的 ESP_PLATFORM 固件，不编译主机 SDL 分支；因此采用 host-level SDL 测试直接运行同一代码路径。
- **hardware validation：NOT RUN**。无实机 Core2/CoreP4X；物理触摸条边界、装配方向与真实按键组合未测。
- **多指触摸：NOT RUN**。SDL 鼠标触摸仅单点，无法覆盖多指。
- **其它板卡：REVIEW**。Paper/Tab5/StamP4XHub 的 `tb_w` 只做代码对照；未搭建这些板卡的主机 SDL 几何。
- **M5GFX 依赖**：M5GFX develop `33fecf6` 尚无 CoreP4X SDL 480x480 尺寸分支（由 M5GFX PR #473 处理）；本记录 CoreP4X 运行使用本地临时 480x480 覆盖，未修改上游。
- 未在本地重跑 ESP32/ESP-IDF CI 矩阵。

## 风险与回滚

- 只读复核：未关闭 PR、未 push 上游、未修改上游仓库；主机测试和本地 M5GFX 临时覆盖均在工作副本中完成，不影响上游。
- PR 保持 OPEN，等待维护者判断是否合并。

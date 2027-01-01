# M5GFX #489：PV61522 ARGB 变更 span 隔离与误差缓冲清理范围评审 报告

## 背景

- 来源：[m5stack/M5GFX#489](https://github.com/m5stack/M5GFX/pull/489)，作者 `ainyan03`，
  英文 PR；是已合并 #481 的后续清理，PR 当时 OPEN 且无已有评论。
- 改动：`src/lgfx/v1/panel/Panel_PV61522.hpp`（+8/-4）与
  `src/lgfx/v1/panel/Panel_PV61522.inl`（+48/-28），head
  `cb300eb36e4469b052d409828f1faee75049f0af`，base develop `6af6163`。
- 目标：只读核对 span 隔离、按活动宽度清理误差缓冲、`int` 转换与注释更新是否符合描述，
  并找出行为回退或边界问题。

## 结论

- 状态：`FAIL`（host-level test 发现 1 项 `epd_text` 行为回退；其余改动通过）。
- 根因或关键判断：
  - span 隔离与误差缓冲清理在 host harness 上成立，未发现越界或残留读取。
  - `writeImageARGB()` 现在把每个变更 span 单独交给 `fs_emit_row()`，只传
    `blended + span_x`、宽度 `sw`、`up = dn = nullptr`
    （`Panel_PV61522.inl:454-463`）。`pv_text_protect()` 使用
    `row[x-1]`、`row[x+1]`、`up`、`dn` 判断近中性薄线对比
    （`Panel_PV61522_dither.inl:543-575`）。未变/透明背景像素不再作为邻居参与，
    导致 `epd_text` 下 ARGB 绘制的近中性边缘像素失去黑白保护。
- 改动范围/兼容影响：仅 `Panel_PV61522`；非 ARGB 的 `writeImage()`、`writePixels()`、
  `writeFillRectPreclipped()`、`copyRect()` 在 96 组 CRC 对照与 base 一致；ARGB 的
  `epd_quality` / `epd_fast` 隔离行为符合描述，`epd_text` 存在上述可见行为变化。

## 证据

### 代码或配置

- `Panel_PV61522.inl:176-207`：抽出 `fs_emit_row()`。
- `Panel_PV61522.inl:209-226`：`fs_process_row()` 仅在 `partial || y == 0` 清活动宽度。
- `Panel_PV61522.inl:430-477`：`writeImageARGB()` 逐 span 调用 `fs_emit_row()`；
  未变/透明像素不再进入误差扩散。
- `Panel_PV61522.inl:320-396`：显式 `int` 转换后的 `writeImage()` / `writePixels()` 比较。
- `Panel_PV61522_dither.inl:543-575`：文本保护依赖当前像素与四邻域亮度差。

### 执行

- 环境：macOS arm64；Apple clang 21.0.0；`g++ -std=c++11 -O2 -Wall -Wextra`。
- 命令（见 `code/run.sh`；对 PR head 与 base develop 各运行一次）：

```bash
./code/run.sh /path/to/M5GFX-checkout-at-cb300eb all
./code/run.sh /path/to/M5GFX-checkout-at-6af6163 all
```

- 结果：
  - Head `cb300eb`：`TOTAL checks=541 failures=0`。
    - 新增 span 隔离 24 组（3 模式 × 4 旋转 × 奇偶 `scan_y`）全部
      `left_alone_mismatch=0 right_alone_mismatch=0 gap_changed=0`。
    - 缓冲清理 9 组（3 模式 × ARGB 预填垃圾 / 多行预填垃圾 / 宽流后窄 partial 行）
      全部 `crc_equal=1` 或 `mismatch_zero=0 mismatch_fresh=0`。
    - 既有 #481 回归 504 项预期断言通过（更新了 #481 合并后已改变的
      `writePixels` 宽度语义断言：现与 `writeImage` 一样重开流）。
  - Base develop `6af6163`：`TOTAL checks=541 failures=24`，失败全部为新增 ARGB
    span 隔离断言（quality/fast 右 span 4–5 px、左 span 0–6 px；text 两侧 5 px），
    证实 PR 确实消除了跨 gap 的误差泄漏。
  - `epd_text` 邻居对照（`evidence/text-neighbor-diff.txt`）：
    - base：`span=1/2` 上 `g120=0 g124=0 g127=0 g128=1 g130=1 g134=1 g138=1 g142=1`。
    - head：`span=1/2` 上上述 8 个灰度全部为 `6`。
  - 96 组非 ARGB CRC（6 操作 × 4 模式 × 4 旋转）base 与 head 逐项一致。
  - 告警：head 仅保留 `Panel_PV61522.inl:597`（`sendHalf`）既有的 1 条
    `-Wsign-compare` 告警，未新增；本次修改的比较行无告警。
  - 虚拟设备 profile 实时检查：45 个 profile，无 PV61522 / 1200×1600 /
    papercolor-max；`papercolor` 为 400×600 E Ink Spectra 6，走 `Panel_ED2208`。
  - PR CI 快照：评审期间未跑完（早先 15 pass / 23 pending，回复发布时 18 pass / 20 pending，
    收尾时 22 pass / 16 pending；见 `evidence/pr-checks*.txt`）。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | host harness 编译通过；仅既有 1 条告警 |
| host-level test | `PASS`（隔离/清理/非 ARGB 回归） | head 541 checks / 0 failures；base 24 failures |
| data_behavior | `FAIL`（`epd_text` ARGB 文本保护） | head 将 120–142 中灰 span 全部映射为 wire 6，base 为 0/1 |
| virtual-device validation | `NOT RUN` | 45 个 profile 无 PV61522 / 1200×1600 / papercolor-max |
| hardware validation | `NOT RUN` | 无 M5PaperColorMax / PV61522 实机 |
| visual_or_physical | `NOT RUN` | host harness 只检查 wire code 与缓冲区，不验证观感 |

## 验证边界

- Host harness 用最小 stub 替换外设总线、FreeRTOS、PSRAM 分配器与 `pixelcopy_t`；
  ARGB 路径按 `blend_rgb_fast<swap565_t, bgra8888_t>` 语义模拟 alpha 混合，不等价于
  虚拟设备或实机验证。
- 未验证真实六色刷新波形、光学观感与温度读取。
- 评审时 PR CI 尚未跑完；作者自述的 CI 结果未等待复核。

## 风险与回滚

- 只读评审：未修改上游仓库、未 push 上游分支、未 close PR。
- 行为回退仅影响 `epd_text` 模式下的 `writeImageARGB()` 路径（例如 `pushAlphaImage`
  的 ARGB 文本与透明贴图）；`epd_quality` / `epd_fast`、非 ARGB 流式绘制以及走
  `writeImage()` 的 `fillRectAlpha` 不受文本保护邻居变化影响。
- 修复方向：保留未变/透明背景的颜色作为文本保护邻居（仅不把其误差并入扩散），或在
  `pv_fs_rows_t` 中提供独立的左右邻居视图；若属于有意行为变更，应更新头文件说明与
  host 测试预期。

## 已发布回复

- https://github.com/m5stack/M5GFX/pull/489#issuecomment-8272809285
- 公开归档：https://github.com/m5agent/agent-work-logs/tree/a7a476f90307b813411a0da987faa0b5a5906d79/records/m5gfx/2027-01-01-pr489-pv61522-argb-spans

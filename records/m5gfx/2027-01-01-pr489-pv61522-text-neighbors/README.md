# M5GFX #489：PV61522 `epd_text` ARGB 背景邻居修复复核

- 日期：`2027-01-01`
- 结果：`PASS`（host-level test + code-level verification：修复已恢复 `epd_text` 文本保护的背景邻居，且未破坏 span 隔离；`virtual-device validation` / `hardware validation` 为 `NOT RUN`）
- 工作类型：`pr_review_followup`
- 问题来源：[m5stack/M5GFX#489](https://github.com/m5stack/M5GFX/pull/489)
  「Panel_PV61522: isolate changed spans in writeImageARGB and scope error buffer clears」，
  作者 `ainyan03`
- 源码版本：修复提交 `38b9727d5f82f70a068cac2acd79681bf685f3f4`（对照 base develop `6af6163`）
- 环境：macOS arm64；Apple clang 21.0.0（host harness，`g++ -std=c++11 -O1 -g -fsanitize=address,undefined`）

## 结论

作者在 `38b9727d` 中通过 `fs_emit_row()` / `pv_fs_rows_t` 的 `has_left` / `has_right`
把 span 边缘的未变背景像素重新暴露给 `pv_text_protect()`，同时保持这些像素不进入误差扩散。
本次复核确认该修复成立：

1. **中性灰文本保护恢复**：在 `epd_text` 下，白色/黑色背景、span 宽 1/2、奇偶 `scan_y`、
   内部/左右边缘/整行/面板左右边界共 384 组场景中，head `38b9727d` 的 span 像素 wire code
   与 base `6af6163` 逐项一致（0 mismatch）；diag 输出恢复为
   `g120/124/127 → 0`、`g128..142 → 1`。
2. **span 隔离保持**：同一宽度（w=64）下，全行双 span 绘制与只绘制单个 span 在
   `epd_quality` / `epd_text` / `epd_fast`、4 个旋转、奇偶 `scan_y` 的 24 组场景中完全一致
   （0 failures）；base 在同组 quality/fast 上仍有 16/24 失败，说明误差泄漏修复未被破坏。
3. **内存安全**：上述 384 组 + 24 组场景在 ASan/UBSan 下全部通过，无越界读写。
4. **上游 CI**：提交 `38b9727d` 的 37 项 check runs 全部 `success`。

证据等级：`host-level test` + `code-level verification`。

## 关键证据

- 修复 diff 与 CI 状态：`evidence/fix-commit-files.json`、`evidence/fix-commit-checks.json`。
- ASan/UBSan host 结果：`evidence/host-head-followup-asan.txt`
  （384 组 base 对照 0 mismatch；24 组同宽隔离 0 failures）。
- base 对照：`evidence/host-base-followup.txt`（同宽隔离 16/24 失败为预期误差泄漏）。
- 中性灰诊断：`evidence/head-text-neighbor-diag.txt`。
- 虚拟设备 profile 实时摘要：`evidence/device-profiles-summary.txt`（45 个 profile，
  无 PV61522 / 1200×1600；`papercolor` 为 400×600 E Ink Spectra 6，走 `Panel_ED2208`）。

## 文件

- `report.md`：完整复核、执行命令与验证边界
- `run.json`：结构化记录
- `evidence/`：host 输出、修复 diff、CI 状态、PR 元数据、设备 profile 摘要
- `code/`：可重建 host harness（`followup` 模式）

## 未覆盖项

- `hardware validation`：`NOT RUN`（无 M5PaperColorMax / PV61522 实机）。
- `virtual-device validation`：`NOT RUN`（实时 45 个 profile 无 PV61522 / 1200×1600；
  `papercolor` 为 400×600 E Ink Spectra 6，走 `Panel_ED2208`）。
- 真实六色观感与刷新波形：`NOT RUN`；host harness 只检查 wire code 与缓冲区。
- 作者自述的 fork CI 与新增 host 测试未在本地重跑；仅核对了上游 PR check runs。

## 已发布回复

- https://github.com/m5stack/M5GFX/pull/489#issuecomment-8273775054
  （1 条英文评论；PR 保持 OPEN，未 close、未 push、未改他人仓库）

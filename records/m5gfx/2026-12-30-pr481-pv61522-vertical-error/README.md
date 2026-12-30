# M5GFX #481：PV61522 单行流垂直误差与宽度检查复核

- 日期：`2026-12-30`
- 结果：`PASS`（`host-level test` + `code-level verification`；`virtual-device validation` 与
  `hardware validation` 为 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：[m5stack/M5GFX#481](https://github.com/m5stack/M5GFX/pull/481)
  「feat(panel): Add mode-aware dithering support for the PV61522 panel」，
  新评论 <https://github.com/m5stack/M5GFX/pull/481#issuecomment-8207627520>
  （`ainyan03`，2026-12-30T02:39:46Z）
- 源码版本：PR head `e91cd1a976bad2e4b753e6cda471d1d22c25e2ca`
- 环境：macOS arm64；Apple clang 21.0.0（以 `g++ -std=c++11 -O2` 编译 host harness）

## 结论

新评论的一项中等行为问题和两项次要说明均可在 `e91cd1a` 上独立确认：

1. **单行流的垂直误差与固定 `scan_y = 0` 图案**：已确认。Host harness 对 48 px 纯灰条带
   的计数与评论表格逐项一致（`epd_quality` gray 64/128/192 的 1 行流为
   `K:32 G:16`、`W:7 G:41`、`W:36 G:12`，连续 8 行流第 7 行为
   `K:18 R:4 G:24 B:2`、`W:14 R:12 G:14 B:8`、`W:31 R:6 G:6 B:5`；
   `epd_fast`/`epd_text` 同样一致）。按从下到上逐行调用 8 次 `writeImage(..., 1)` 时，
   三种模式的 8 行颜色计数全部相同（`8/8`），即每行重复同一个从左到右的
   `scan_y = 0` 固定图案。原因是 `fs_finish()` 对未续行的单行流按 `partial`/`has_next=false`
   处理（`Panel_PV61522.inl:167-205`），没有上/下行邻接与蛇形方向变化。
2. **`Panel_PV61522.hpp` 注释完整性**：已确认。头文件注释只写了图像/像素流在非
   `epd_fastest` 时使用校准抖动，未提及含透明像素行降级为最近色
   （`Panel_PV61522.inl:282-294`）和 PSRAM 分配失败回退（`Panel_PV61522.inl:81-87`）。
3. **`writePixels()` 宽度检查不对称**：已确认。在已有声明宽度 40 的流处于
   `fs_col() == 0` 时，用宽 48 的窗口调用 `writePixels()` 会继续该流，前 32 px
   被流式送入后因 `col + n > 40` 触发 `fs_finish()`，最后 16/16 px 走最近色；
   对照窗口宽 40 时最后 16 px 最近色为 `6/16`，改用 `writeImage()` 宽 48 则因宽度变化
   重新开流，最后 16 px 最近色为 `10/16`。`writePixels()` 在 `Panel_PV61522.inl:438-446`
   缺少 `writeImage()` 在 `fs_col() == 0` 时对 `w == width` 的检查。

证据等级：`host-level test` + `code-level verification`。

**建议**：中等项影响从下到上 BMP、逐行变化的仿射变换及 `writeImageARGB()`/`copyRect()`
等常见调用路径；若修复范围可控，建议在 #481 内处理（或至少把单行流/垂直分块限制写进
PR 说明与头文件），否则可拆 follow-up，但需在合并前明确记录该限制。两项次要项改动很小，
可在 #481 一并处理。

## 关键证据

- Host harness 全量：`evidence/host-all.txt`，505 checks / 0 failures
  （前轮 490 项 + 本轮 15 项）。
- 单行流与自下而上对照：`evidence/host-stream.txt`（12 checks / 0 failures），
  计数与评论表格一致，自下而上 3 种模式均 `identical_code_counts_rows=8/8`。
- `writePixels()` 宽度不对称：`evidence/host-width.txt`（3 checks / 0 failures）。
- 新评论原文：`evidence/reviewer-comment-8207627520.json`。
- PR CI 快照：`evidence/pr-checks.txt`（37/37 pass）。
- 虚拟设备 profile 实时摘要：`evidence/device-profiles-summary.txt`（45 个 profile，
  无 PV61522 / 1200×1600 / papercolor-max）。

## 文件

- `report.md`：复核报告、复现步骤与验证边界
- `run.json`：结构化记录
- `evidence/`：新评论原文、host 输出、CI 快照、设备 profile 摘要
- `code/`：可重建 host harness（新增 `stream` / `width` 定向运行参数）

## 未覆盖项

- `hardware validation`：`NOT RUN`（无 M5PaperColorMax / PV61522 实机；作者实机验证为作者
  自述，本次未复验）。
- `virtual-device validation`：`NOT RUN`。实时列表 45 个 profile 无 PV61522 / 1200×1600 /
  papercolor-max；`papercolor` 为 400×600 E Ink Spectra 6，走 `Panel_ED2208`。
- 真实六色观感与光学表现：`NOT RUN`；host harness 只统计 wire code。

## 已发布回复

- <https://github.com/m5stack/M5GFX/pull/481#issuecomment-8207729639>
  （1 条英文评论；PR 保持 OPEN，未 close、未 push、未改他人仓库）

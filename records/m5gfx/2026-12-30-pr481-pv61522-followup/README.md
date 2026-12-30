# M5GFX #481：PV61522 新评审意见的修复复核

- 日期：`2026-12-30`
- 结果：`PASS`（`host-level test` + `code-level verification`；`virtual-device validation` 与
  `hardware validation` 为 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：[m5stack/M5GFX#481](https://github.com/m5stack/M5GFX/pull/481)
  「feat(panel): Add mode-aware dithering support for the PV61522 panel」，
  新评论 <https://github.com/m5stack/M5GFX/pull/481#issuecomment-8182450151>
  （作者 `ainyan03`，2026-12-29T10:28:36Z）
- 源码版本：修复后 head `e91cd1a976bad2e4b753e6cda471d1d22c25e2ca`
  （2026-12-30 09:51:21 +0800，晚于上述评论）；对照旧 head
  `28f98e810bc09ddface3308f1db2e9dd132a4bc4`（已评审版本）
- 环境：macOS arm64；Apple clang 21.0.0（以 `g++ -std=c++11` 编译 host harness）

## 结论

新评论提出的两个行为问题在当前 head `e91cd1a` 均已修复，四个次要问题/建议也已处理：

1. 空裁剪窗口的 `writePixels()` 死循环：`e91cd1a` 在入口检查
   `_xe < _xs || _ye < _ys || _xe >= _width || _ye >= _height` 后直接返回。旧 head 上
   `setAddrWindow(1300, 0, 16, 16)` 对应的窗口 `1200..1199` 会挂死（3 秒超时退出码 124）
   且无法完成；新 head 立即返回且缓冲区不变。
2. 窄 `h == 1` 后续行回退最近色：`e91cd1a` 没有改 `writeImage()` 的续行判定，而是在
   `fs_finish()` 对未完成尾行按实际宽度单独做扩散（`fs_process_row(..., partial=true)`，
   清空误差缓冲、不使用上下行邻接），完整行仍保持连续扩散。实测
   `writeImage(X,y,W,1)` 后接 `writeImage(X,y+1,w2,1)`（`0 < w2 < W`）在 quality/text/fast
   下均不再等于最近色结果，并与单独绘制的同宽抖动行输出一致；旧 head 该行
   `diff_vs_nearest=0`，6 项检查失败。
3. 次要项：黑墨水惩罚注释改为说明 `yb >= 144` 仍保持满权重（未改 ramp）；PSRAM 分配失败
   新增 `ESP_LOGW`（实测每次失败 init 恰好一次）；`Panel_PV61522.hpp` 增加 draw-time 模式绑定
   与最近色路径说明；`pv_fetch_chunk()` 增加 `fp_skip` 为空和未推进时的保护。

证据等级：`host-level test`（实际 head 面板与抖动源码 + 最小 host stub）＋
`code-level verification`。

## 关键证据

- Host harness（修复后 head）：`evidence/host-fixed-all.txt`，490 checks / 0 failures
  （原 476 项回归 + 14 项新增检查）。
- 旧 head 对照：`evidence/host-old-empty-timeout.txt`（空窗口挂死，3 秒超时退出码 124）、
  `evidence/host-old-narrow.txt`（窄后续行回退最近色，6 failures）。
- 修复后窄行专项：`evidence/host-fixed-narrow.txt`（0 failures）。
- 修复提交 diff：`evidence/fix-commit-e91cd1a.diff`；提交历史：`evidence/pr-head-history.txt`。
- 新评论原文：`evidence/reviewer-comment-8182450151.json`。
- PR CI 状态快照：`evidence/pr-checks.txt`。
- 虚拟设备 profile 实时摘要：`evidence/device-profiles-summary.txt`（45 个 profile，无
  `papercolor-max` / PV61522 / 1200×1600；`papercolor` 为 400×600 走 `Panel_ED2208`）。

## 文件

- `report.md`：复核报告、复现步骤与验证边界
- `run.json`：结构化记录
- `evidence/`：评论原文、提交历史与 diff、host 输出、CI 快照、设备 profile 摘要
- `code/`：可重建 host harness（含新增 14 项检查与定向运行参数）

## 未覆盖项

- `hardware validation`：`NOT RUN`（无 M5PaperColorMax / PV61522 实机；真实波形、刷新时序与
  六色光学/标定表现未验证）。
- `virtual-device validation`：`NOT RUN`。实时虚拟设备列表 45 个 profile 中无
  `papercolor-max` / PV61522 / 1200×1600 profile；`papercolor` 为 400×600 E Ink Spectra 6，
  走 `Panel_ED2208`，不能执行本 PR 的 `Panel_PV61522` 路径。
- 真实颜色准确度与主观观感：`NOT RUN`；host harness 只比较 wire code 与状态机行为。
- PR CI：37/37 项 `SUCCESS`（`evidence/pr-checks.txt`）。

## 已发布回复

- <https://github.com/m5stack/M5GFX/pull/481#issuecomment-8206709934>
  （1 条，英文；PR 保持 OPEN，未 close、未 push、未改他人仓库）

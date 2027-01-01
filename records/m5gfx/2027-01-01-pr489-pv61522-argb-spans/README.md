# M5GFX #489：PV61522 ARGB 变更 span 隔离与误差缓冲清理范围评审

- 日期：`2027-01-01`
- 结果：`FAIL`（host-level test：变更符合描述，但发现 1 项 `epd_text` 文本保护行为回退；`
  `virtual-device validation` / `hardware validation` 为 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：[m5stack/M5GFX#489](https://github.com/m5stack/M5GFX/pull/489)
  「Panel_PV61522: isolate changed spans in writeImageARGB and scope error buffer clears」，
  作者 `ainyan03`
- 源码版本：PR head `cb300eb36e4469b052d409828f1faee75049f0af`（base develop `6af6163`）
- 环境：macOS arm64；Apple clang 21.0.0（以 `g++ -std=c++11 -O2` 编译 host harness）

## 结论

PR 的三项改动本身均按描述工作，未发现越界、缓冲残留读取或非 ARGB 路径回归，
但 span 隔离改变了 `epd_text` 模式下的文本保护邻居上下文，构成 1 项需要作者处理的回退：

1. **ARGB 变更 span 隔离**：PR head 上 `epd_quality` / `epd_text` / `epd_fast` 三种模式、
   4 个旋转、奇偶 `scan_y` 下，全行 ARGB 绘制中左/右变更 span 的结果与单独绘制该 span
   完全一致（24/24 组 `left_alone_mismatch=0 right_alone_mismatch=0 gap_changed=0`）；
   base develop 上同组出现 24/24 失败（例如 `quality rot=0 y=20` 右 span 4 px 不一致、
   `y=21` 左 span 6 px 不一致），证明确实消除了跨透明/未变像素的误差泄漏。
2. **误差缓冲按活动宽度清理**：把 `_fs_row` 预先填满垃圾后执行 ARGB span、多行
   `writeImage`、宽流之后的窄 partial `writePixels`，结果与清零缓冲完全一致；
   partial 行结果也与全新面板一致（三种模式全部通过），未观察到越界读取。
3. **显式 `int` 转换**：除去 `sendHalf` 既有的一处 `unsigned`/`int` 告警外，本次修改的
   比较不再产生告警；非 ARGB 场景的 96 组 CRC 与 base 逐项相同。
4. **`epd_text` 行为回退**：新 `writeImageARGB()` 对每个 span 仅传入
   `blended + span_x`、宽度 `sw`、`up=dn=nullptr`（`Panel_PV61522.inl:454-463`）；
   `pv_text_protect()` 依赖 `row[x±1]` / `up` / `dn`（`Panel_PV61522_dither.inl:543-575`）。
   透明/未变的背景邻居不再参与文本保护。实测在白色 code 1 背景上绘制 1 px 或 2 px
   宽、不透明中性灰（值 120/124/127/128/130/134/138/142）span 时，base 输出 wire code
   0（<128）或 1（>=128），PR head 全部输出 wire code 6（校准 G 墨/中灰墨），不再保护成
   黑白文字色。

证据等级：`host-level test` + `code-level verification`。

**建议**：若 span 隔离是预期目标，请仅在误差扩散阶段隔离未变像素，而让
`epd_text` 的 `pv_text_protect()` 仍能看到未变背景的真实邻居颜色；或者明确说明
`epd_text` 下 ARGB 边缘不再做背景邻居对比并更新头文件/测试预期。

## 关键证据

- Host harness 全量：`evidence/host-head-all.txt`（541 checks / 0 failures）；
  base 对照 `evidence/host-base-all.txt`（541 checks / 24 failures，均为新增 span 隔离断言）。
- `epd_text` 邻居上下文差异：`evidence/text-neighbor-diff.txt`。
- 96 组非 ARGB CRC 对照：`evidence/host-summary.txt`（base == head）。
- 虚拟设备 profile 实时摘要：`evidence/device-profiles-summary.txt`（45 个 profile，
  无 PV61522 / 1200×1600 / papercolor-max；`papercolor` 为 400×600 走 `Panel_ED2208`）。
- PR 元数据与 CI 快照：`evidence/pr-metadata.json`、`evidence/pr-checks.txt`。

## 文件

- `report.md`：完整评审、复现步骤与验证边界
- `run.json`：结构化记录
- `evidence/`：host 输出、文本保护对照、PR 元数据、CI 与设备 profile 摘要
- `code/`：可重建 host harness（`all` / `argb` / `scope` / `textdiag` / `dump`）

## 未覆盖项

- `hardware validation`：`NOT RUN`（无 M5PaperColorMax / PV61522 实机；作者实机/CI
  结果未在本次复核中复验）。
- `virtual-device validation`：`NOT RUN`。实时列表 45 个 profile 无 PV61522 / 1200×1600 /
  papercolor-max；`papercolor` 为 400×600 E Ink Spectra 6，走 `Panel_ED2208`。
- 真实六色观感与光学表现：`NOT RUN`；host harness 只检查 wire code 与缓冲区。
- 评审时 PR CI 仍在排队（早先快照 15 pass / 23 pending，回复发布时 18 pass / 20 pending，收尾时 22 pass / 16 pending），未等待全部完成。

## 已发布回复

- https://github.com/m5stack/M5GFX/pull/489#issuecomment-8272809285
  （1 条英文评论；PR 保持 OPEN，未 close、未 push、未改他人仓库）
- 公开归档：https://github.com/m5agent/agent-work-logs/tree/a7a476f90307b813411a0da987faa0b5a5906d79/records/m5gfx/2027-01-01-pr489-pv61522-argb-spans

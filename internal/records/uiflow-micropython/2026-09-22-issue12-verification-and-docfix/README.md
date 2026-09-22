# UIFlow2 剩余 issue 复核与文档修复

- 日期：`2026-09-22`
- 结果：`PARTIAL`（2 项 issue 可修部分已修；3 项按约束不可修）
- 工作类型：`code_review`
- 问题来源：用户要求把剩余未修复 issue 中「只修 bug、不动接口」的部分提交 PR
- 源码版本：内网 `uiflow_micropython` @ `122954de`（分支 `m5agent/uiflow2-fixes-20260922`）

## 结论

按「只修 bug、不新增功能、不改接口」的约束逐条评估 5 个 issue：

- **可修并已修**：#11（文档缺口）、#12（文档与实现不一致）
- **不可修**：#13（需改运行时返回值语义）、#14（需新写 API 文档）、#15（需逐项真机证据 + 新写引脚说明）

复核中**更正了此前报告的一处误判**：`get_text` / `set_shadow` / `unset_shadow` 对 `M5Msgbox`
实际存在，原 issue 清单不准确，已在 issue 里更正。

## 关键证据

- 评估与改动：`report.md`
- 方法可用性核对：`evidence/method-matrix.md`

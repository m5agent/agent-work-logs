# 内部 GitLab 近30天 AI 优化度审计（修订版）

- 日期：`2026-10-16`
- 结果：`REVIEW`
- 工作类型：`report`
- 问题来源：内部 GitLab 全量可见项目盘点
- 数据窗口：30 天主榜 `2026-09-16` 至 `2026-10-16`；趋势窗 `2026-07-16` 起
- 统计口径：剔除 dev.bot 自有仓库和 m5agent/dev.bot 作者提交

## 结论

对 1004 个可见项目完成范围核对，剔除 2 个 dev.bot 自有仓库后为 1002 个；近 30 天有剩余非自有提交的 76 个仓库进入主榜，共 718 次非自有提交。按 AI 证据 70 分、工程优化 30 分评分，A/B/C/D = 5/12/48/11。

根目录 AGENTS.md 缺失 72/76（94.7%）；含嵌套目录仍缺失 70/76（92.1%）。agent-like 提交共 43/718（6.0%），其中直接作者/关键词证据 15 次，结构化说明补充识别 28 次；64/76（84.2%）仓库未观察到 agent-like 提交。

## 关键证据

- `evidence/summary.json`：修订版汇总统计。
- `evidence/repo-ai-metrics.csv`：76 仓完整指标、AGENTS.md 标记、agent-like 字段和分数。
- `evidence/people-ai-metrics.csv`：排除自有提交后的 18 名实名人员指标。
- `evidence/ai-adoption-repo-dashboard.html`：修订版交互看板。
- `evidence/ai-adoption-overview.png`：修订版静态总览。

## 文件

- `report.md`：完整中文审计报告。
- `run.json`：结构化执行记录。
- `evidence/`：汇总、CSV、HTML 和 PNG。
- `code/`：采集、AGENTS.md 扫描、评分、渲染和截图脚本。

## 未覆盖项

- 未做逐仓构建、烧录、硬件或运行验证。
- 结构化提交识别是启发式，不等于 AI 作者证明。
- 未修改、评论、评审、合并、打标签或推送任何被审计仓库。

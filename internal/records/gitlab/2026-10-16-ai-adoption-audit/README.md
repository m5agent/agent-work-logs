# 内部 GitLab 近30天 AI 优化度审计

- 日期：`2026-10-16`
- 结果：`REVIEW`
- 工作类型：`report`
- 问题来源：内部 GitLab 全量可见项目盘点
- 数据窗口：30 天主榜 `2026-09-16` 至 `2026-10-16`；趋势窗 `2026-07-16` 起
- 审计方式：只读 GitLab REST API、提交/分支/文件树/MR 元数据和重点 diff 抽样

## 结论

对 dev.bot 可见的 1004 个内部 GitLab 项目完成范围核对，其中 79 个仓库在近 30 天有默认分支提交，纳入主榜。按 AI 证据层 70 分、工程优化层 30 分评分，A/B/C/D = 3/6/38/32；16 个仓库观察到直接 AI 证据，70 个仓库抽样审查了 166 个提交。个人仓库与组仓库平均分接近，个人仓库贡献了更多近期提交。

## 关键证据

- `evidence/summary.json`：汇总数和分布。
- `evidence/repo-ai-metrics.csv`：79 仓完整指标、分项分、证据等级和趋势。
- `evidence/people-ai-metrics.csv`：18 名实名人类人员和 1 个 agent 账号的协作成熟度。
- `evidence/ai-adoption-repo-dashboard.html`：可筛选的完整仓库明细。
- `evidence/ai-adoption-overview.png`：静态总览和完整评分卡。

## 文件

- `report.md`：完整中文审计报告。
- `run.json`：结构化执行记录。
- `evidence/`：汇总、CSV、HTML 和 PNG。
- `code/`：采集、评分、渲染、截图和验证脚本。

## 未覆盖项

- 未做逐仓构建、烧录、硬件或运行验证。
- 未根据代码风格推断作者；`NONE_OBSERVED` 表示本次未观察到 AI 证据。
- 未修改、评论、评审、合并、打标签或推送任何被审计仓库；仅更新内部 work-log。

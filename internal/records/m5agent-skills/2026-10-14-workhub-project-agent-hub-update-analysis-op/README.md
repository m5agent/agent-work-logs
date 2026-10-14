# workhub-project-agent：拉取 Hub 大版本更新（新增 analysis 操作）并验证

- 日期：`2026-10-14`
- 结果：`PASS`（拉取、安装、字节一致校验、新能力端到端验证均通过）
- 工作类型：`infra_baseline` + `report`
- 问题来源：用户要求「再更新一下日报 skill」（按 2026-10-13 已澄清的口径：用 Hub 新版本更新本机技能）
- 版本：`updateCount 7 → 17`；`updatedAt 2026-10-14T07:01:18Z`（本机时间 15:01）；包大小 `20077 → 31461`；文件 `4 → 5`
- 环境：Apple Silicon 工作站；技能自带只读客户端；内网 Skill Hub 与 WorkHub MCP（端点未公开）

## 结论

Hub 上出现**连续 10 次更新后的大版本**。核心变化是新增服务端 **`operation="analysis"`**：
一次只读调用即可完成"限定日期区间的取数 + 完整分页 + 确定性聚合 + 证据索引"，直接产出项目/任务级进度素材
（含 `progress_series`、`stall_days`、`state`、`risk_tasks`）。这正好对应 2026-10-13 提交给优化人员的
"缺具体项目进度与节点"的核心缺口。

同时修掉了反馈中的多项 P0/P2：

| 我的反馈项 | 新版状态 | 实测证据 |
| --- | --- | --- |
| P0 区间/多值静默只取首值 | **已修** | 多值列表 `{"uid":[9001,8011]}` 总数 239 = 146+93（精确等于分别查询之和）；自然语言区间改为 HTTP 422 并提示改用 query_plan |
| P0 无实体类型过滤 | **已修** | `query_plan.entity` 强制记录类型：`entity=project/task/daily` 各返回 20/20 同类型记录 |
| P2 无员工维度接口 | **已修** | `analysis --uid` 支持按人分析 |
| P2 订单无状态拆分 | **已修** | 订单计数返回 13 个状态桶 + 9 个分组标签（cancelled/failed/paid/production/received/reviewing/unfinished/unshipped） |
| P1 空值语义/参数范围未文档化 | **部分开放** | 项目层 `percent/stage/hours/status` 仍为空；SKILL.md 仍未列出 CLI 参数范围（客户端会硬报错，影响可控） |

## 关键证据

- 安装校验：本地技能目录与 Hub 包 `diff -r` 无差异；新增 `references/progress-expert-prompt.md`。
- analysis 全量取数（2026-09-01 ~ 2026-10-13）：**4 页 / 157 项目 / 740 任务 / 2967 条日报 / 56 人 / 10292 小时**；
  末页 `has_more=false`、`complete=true`、`bounded=false`、`analysis_version=progress-v2`。
- 汇总口径：已完成任务 271、停滞任务 9、风险任务 96；任务级字段含 `progress_series`、`last_percent`、`max_percent`、`stall_days`、`state`、`evidence_ids`。
- 7 天窗口（`progress_summary`，2026-10-07~10-13）：95 项目 / 268 任务 / 556 条日报 / 1952 小时 / 完成 47 / 停滞 2 / 风险 46。
- 分页语义：`summary` 中为不受页大小限制的业务总数；`pagination.tasks_total` / `projects_total` 为需翻页传输的行数。
- 参数校验：analysis 缺日期报错；`--max-tasks` 1–500、`--max-projects` 1–200 越界报错。
- 冒烟：`status`/`read` 更新后仍正常（read 返回 1 条、missing 为空）。

## 文件

- `report.md`：完整报告（变更审阅、验证、边界、回滚）
- `run.json`：机器可读记录
- `evidence/update-and-verification.txt`：变更摘要与验证明细（脱敏）

## 未覆盖项

- **未重启验证加载**：技能内容更新需重启 Codex App 才重新注入，本次未重启。
- **未按 `progress-expert-prompt.md` 产出管理层材料**：本次只验证 operation 可用与字段完整，未生成最终成稿。
- **未与其他版本交叉核对**：只验证当前版本行为。
- **分页边界未穷尽**：未测快照过期、游标失效、并发写入一致性。
- **仍开放项**：项目层 `percent`/`stage` 空置；CLI 参数范围未文档化。

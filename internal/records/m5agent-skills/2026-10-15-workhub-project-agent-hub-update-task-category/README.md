# workhub-project-agent：拉取 Hub 更新（新增 task_category 与 read 分页）并验证

- 日期：`2026-10-15`
- 结果：`PASS`（拉取、安装、字节一致、新能力验证通过）
- 工作类型：`infra_baseline` + `report`
- 问题来源：用户要求「再去 skillhub 更新一下日报 skill」
- 版本：`updateCount 17 → 21`；`updatedAt 2026-10-15T04:04:18Z`（本机 12:04）；包体 `31461 → 38676`；文件数 5（不变）
- 环境：Apple Silicon 工作站；技能自带只读客户端；内网 Skill Hub 与 WorkHub MCP（端点未公开）

## 结论

本次更新补齐了 `task_category` 过滤与 `read` 分页等能力，并针对 2026-10-14 反馈的"卡点分析不要塞普通任务"给出了
使用约束（问卡点必须传 `task_category="risk"`）。

**但 2026-10-14 反馈的 `blocker` 信号精度问题没有修**：`task_category="risk"` 只是把风险子集**筛出来**，
子集本身的判定仍然是"正文含『问题』即标 blocker"——20 个风险任务里 **3 个已完成 100%**、**15 个只是正文含「问题」**、
仅 **1 个**含明确阻塞措辞。因此该子集目前**不能直接当作卡点清单**。

## 关键证据

- 安装校验：本地技能目录与 Hub 包 `diff -r` 无差异（并清理了本地多余的 `scripts/__pycache__`）。
- **新能力 1 `task_category`**：`risk` → 选中 20 任务 / 16 项目；`all` → 108 / 54；筛选生效且分页随子集收敛（`tasks_total=20`）。
- **新能力 2 `read` 分页**：`--limit` 上限放宽到 100；`read` 支持 `--snapshot-id`+`--cursor` 翻页（实测 3 条资源按 limit=1 可续页取回）。
- **新能力 3 `search` 可只用 `--query-plan`**：`{"entity":"project","pid":[431,296,324]}` 精确返回 3 条、PID 与请求一致。
- **参数校验**：`search` 无 query/plan 报错；`search --limit 51` 报错（1–20）；`read --limit 100` 通过（1–100）。
- **回归（未修）**：`task_category=risk` 的 20 条中 3 条 `state=completed`/`last_percent=100`；15/20 正文含「问题」；
  含明确阻塞措辞（等待/依赖/受阻/卡住/未到货/缺料/卡点/外部）仅 1 条。

## 文件

- `report.md`：完整报告（变更审阅、验证、边界、回滚）
- `run.json`：机器可读记录
- `evidence/update-and-verification.txt`：变更摘要与验证明细（脱敏）

## 未覆盖项

- **未重启验证加载**：技能更新需重启 Codex App 才重新注入，本次未重启。
- **未按新规范产出管理层材料**：只验证能力可用。
- **分页边界未穷尽**：未测快照过期、游标失效。
- **一次不可复现的报错**：验证过程中出现过一次 `read` 续页参数报错，随后连续 3 次复跑均正常，未复现，故不记为缺陷。
- **仍开放**：`blocker` 信号精度、项目层 `percent`/`stage` 空置、CLI 参数范围仍未全部写入文档。

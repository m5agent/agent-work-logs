# workhub-project-agent 拉取 Hub 更新（task_category / read 分页）与验证报告

## 背景

- 来源：用户要求「再去 skillhub 更新一下日报 skill」。
- 前置检查：Hub `updateCount` 从 17 涨到 **21**，`updatedAt 2026-10-15T04:04:18Z`，包体 31461 → **38676**。
- 目标：审阅变更 → 安装 → 校验 → 验证新能力，并对上一次反馈的问题做回归。

## 结论

- 状态：`PASS`
- 本次更新内容：
  1. analysis 新增 **`--task-category {all,risk,stalled,completed,active}`**，并在 SKILL.md 明确规定「问卡点/风险/阻塞必须传 `risk`，不要把普通任务带入卡点分析」——直接回应 2026-10-14 的反馈。
  2. **`read` 支持分页**：`--limit` 上限放宽到 100，支持 `--snapshot-id` + `--cursor` 续页（search 仍为 1–20）。
  3. `search` 允许**只用 `--query-plan`**（不再强制 `--query`）。
  4. 报错信息细化（区分 search/read 的 limit 区间）。
  5. 文档补充：首次 analysis 响应会物化服务端短时快照，后续分页取自同一快照。
- **仍开放的反馈项**：`blocker` 信号**判定精度未修**。`task_category=risk` 只做了**筛选**，子集本身仍按"正文含『问题』"打标：20 条风险任务中 3 条已完成 100%、15 条仅含「问题」、仅 1 条含明确阻塞措辞。因此该子集当前**不能直接作为卡点清单**引用。
- 改动范围：仅替换本机技能目录（5 个文件）；未改服务端与 `config.toml`；未写业务数据。

## 证据

### 客户端审阅

新增 `--task-category`；`read` 分页参数；`search` 的 query/query-plan 均可单独使用。参数校验更明确。
**未发现凭据读取、外部命令执行或写操作**，仍为只读客户端。

### 新能力验证

| 验证项 | 形态 | 结果 |
| --- | --- | --- |
| risk 过滤 | analysis `--task-category risk`（单日） | selected 20 任务 / 16 项目；分页随子集收敛（`tasks_total=20`） |
| all 对照 | analysis `--task-category all`（同日） | selected 108 / 54 |
| read 分页 | 3 个资源 + `--limit 1`，随后仅带 snapshot+cursor 续页 | 首页 `returned=1`、`has_more=true`、`total=3`；续页正常（连续 3 次复跑均 OK） |
| search 仅 query-plan | `{"entity":"project","pid":[431,296,324]}` | `query_path=sql`、total=3、返回 PID 与请求完全一致 |
| 参数校验 | 无 query/plan；`--limit 51`（search）；`--limit 100`（read） | 前两者报错、后者通过 |

### 风险子集精度回归（未修）

```text
task_category=risk 取全 20 条：
  state：active 17 / completed 3
  已完成(100%)：3 条
  正文含「问题」：15/20
  含明确阻塞措辞（等待/依赖/受阻/卡住/未到货/缺料/卡点/外部）：1 条
典型误报：正文「任务完成度：100%……模具化设计和结构问题点修改，报价资料已发出」→ state=completed 仍标 blocker
```

### 本地清理

本机技能目录存在 `scripts/__pycache__`（Python 导入产生），已删除；清理后与 Hub 包 `diff -r` 无差异。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | 5 个文件落盘；与 Hub 包 `diff -r` 无差异（含清理后） |
| transport | `PASS` | analysis / read 分页 / search(query-plan) 均调用成功 |
| device_response | `PASS` | analysis `complete=true`；read 分页返回 `has_more`/`next_cursor`/`total` 且可续页 |
| data_behavior | `PASS` | risk 子集 20/16 与 all 108/54 自洽，`selected_*` 字段与分页总数一致 |
| visual_or_physical | `NOT RUN` | 不涉及硬件 |
| review | `PASS` | 先逐文件审阅客户端与文档再安装；未直接采信服务端信号 |
| delivery | `PASS` | 新版已安装；本条记录已提交并推送内部 GitLab |

## 验证边界

1. **未重启验证加载**：技能更新需重启 Codex App 才重新注入，本次未重启。
2. **未按新规范产出管理层材料**：只验证能力可用与字段完整。
3. **分页边界未穷尽**：未测快照过期、游标失效。
4. **一次不可复现的报错**：验证中 `read` 续页曾报一次参数错误，随后连续 3 次复跑均正常，未复现，故不记为缺陷。
5. **仍开放**：`blocker` 判定精度、项目层 `percent`/`stage` 空置、CLI 参数范围未全部入文档。

补测条件：需要卡点清单时，应先在 risk 子集上人工核对（或等服务端修正判定）再引用。

## 风险与回滚

- 不可逆操作：无。仅覆盖本机技能目录并删除本地 `__pycache__`。
- 影响面：本机技能新增 task_category 与 read 分页；search/analysis 行为向后兼容（回归通过）。
- 回滚：`~/Documents/skill-hub-backups/2026-10-15-workhub-project-agent-before-pull.zip`。
- 数据边界：本记录不含内网端点、同事姓名与产品名称。

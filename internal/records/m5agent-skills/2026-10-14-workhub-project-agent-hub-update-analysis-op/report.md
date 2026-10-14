# workhub-project-agent 拉取 Hub 大版本（analysis 操作）与验证报告

## 背景

- 来源：用户要求「再更新一下日报 skill」。按 2026-10-13 已澄清的口径，「更新」= 用 Skill Hub 上的新版本更新本机技能。
- 前置检查：Hub `updateCount` 已从 7 涨到 **17**，`updatedAt 2026-10-14T07:01:18Z`，包体 20077 → **31461**，文件 4 → **5**。
- 目标：审阅变更 → 安装 → 校验 → **验证新能力真实可用**（而非只看文档）。

## 结论

- 状态：`PASS`
- 核心变化：新增服务端 **`operation="analysis"`**，把"限定日期区间取数 + 完整分页 + 确定性聚合 + 证据索引"收敛为一次只读操作，
  直接产出项目/任务级进度素材（`progress_series`、`stall_days`、`state`、`risk_tasks`、`evidence_ids`）。
  这正是 2026-10-13 反馈中"缺具体项目进度与节点"的核心缺口，**已被上游以此方案解决**。
- 反馈修复情况：
  - **P0 区间/多值静默只取首值 → 已修**：结构化多值列表正确解析（`[9001,8011]` 总数 239 = 146+93）；
    自然语言区间改为 **HTTP 422 并给出可执行提示**，不再静默降级。
  - **P0 无实体过滤 → 已修**：`query_plan.entity` 可强制 project/task/daily/order。
  - **P2 无员工维度接口 → 已修**：`analysis --uid`。
  - **P2 订单无状态拆分 → 已修**：13 个状态桶 + 9 个分组标签。
  - **P1 部分开放**：项目层 `percent`/`stage` 仍为空；CLI 参数范围仍未写进 SKILL.md（但客户端硬报错，影响可控）。
- 改动范围：仅替换本机技能目录（5 个文件）；未改服务端、未改 `config.toml`、未写入业务数据。

## 证据

### 客户端审阅

新增 `--operation analysis` 与参数 `--analysis-profile`、`--date-start/--date-end`、`--date-range START END`、
`--pid`、`--uid`、`--no-evidence`、`--max-tasks 1–500`、`--max-projects 1–200`，支持 cursor/snapshot 翻页；
analysis 与 search/read 参数互斥。**未发现凭据读取、外部命令执行或写操作**，仍为只读客户端。

### analysis 端到端（2026-09-01 ~ 2026-10-13，long_window）

```text
4 页取完：projects 157/157、tasks 740/740
末页：has_more=false、complete=true、bounded=false、analysis_version=progress-v2

summary: daily_report_count 2967 · date_count 33 · project_count 157 · task_count 740
         person_count 56 · total_hours 10292.0
         completed_task_count 271 · stalled_task_count 9 · risk_task_count 96

tasks 字段：progress_series / last_percent / max_percent / stall_days / state / signals / evidence_ids
首页样本 state：stalled 9 · completed 96 · dormant 95；stall_days>0 共 44
```

### 短窗口（2026-10-07 ~ 2026-10-13，progress_summary）

```text
summary: daily_report_count 556 · project_count 95 · task_count 268 · person_count 54
         total_hours 1952.0 · completed 47 · stalled 2 · risk 46
```

### 反馈项回归验证

| 验证 | 命令/形态 | 结果 |
| --- | --- | --- |
| 实体强制过滤 | `query_plan.entity=project/task/daily` | 各返回 20/20 同类型记录 |
| 多值列表 | `{"uid":[9001,8011]}` | total 239 = 146 + 93（精确求和，列表被解析） |
| 多值 PID | `{"pid":[431,296]}` | total 164，首页含两个 PID |
| 自然语言区间 | `UID 1000 到 5000 …` | **HTTP 422** + 提示改用 query_plan 列表（不再静默取首值） |
| 订单状态拆分 | 订单计数 | 13 个状态桶 + 9 个分组标签 |
| 参数校验 | `--max-tasks 600` / 缺日期 | 均明确报错 |
| 冒烟 | `status` / `read` | ok / returned=1、missing=[] |

### 新增文档

`references/progress-expert-prompt.md`：规定 analysis 的管理层材料输出规范（先翻页到 `has_more=false` 再合并；
停滞以 `stall_days`/`state`/`progress_series` 为准；卡点归类限"真实停滞/等待外部/管理真空"；≤2200 字）。
SKILL.md 新增「Report activity dates」：`last_report_date` 不等于实际进度；历史窗口不应要求全局日期上限。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | 5 个文件落盘；与 Hub 包 `diff -r` 无差异 |
| transport | `PASS` | analysis 4 页翻页成功；search/read/status 冒烟正常 |
| device_response | `PASS` | `complete=true`、`bounded=false`、`analysis_version=progress-v2`；分页字段齐备 |
| data_behavior | `PASS` | 多值列表总数 = 两个单值之和；entity 过滤 100% 同类型；订单状态桶求和校验可用 |
| visual_or_physical | `NOT RUN` | 不涉及硬件 |
| review | `PASS` | 先逐文件审阅客户端代码再安装；确认无凭据/写操作 |
| delivery | `PASS` | 新版已安装；本条记录已提交并推送内部 GitLab |

## 验证边界

1. **未重启验证加载**：技能更新需重启 Codex App 才重新注入，本次未重启。
2. **未产出管理层材料**：只验证 operation 可用与字段完整，未按 `progress-expert-prompt.md` 生成最终成稿。
3. **分页边界未穷尽**：未测快照过期、游标失效、并发写入一致性。
4. **仍未修的项**：项目层 `percent`/`stage` 空置；CLI 参数范围未文档化；空值语义未说明。
5. **版本跨度大**：从 updateCount 7 直接到 17，中间 10 次变更只按终态审阅，未逐版追踪。

补测条件：需要管理层材料时，按新 reference 的规范用 analysis 输出；需要确认加载，重启 Codex App。

## 风险与回滚

- 不可逆操作：无。仅覆盖本机技能目录。
- 影响面：本机该技能新增 analysis 能力；search/read 行为保持兼容（冒烟通过）。
- 回滚：`~/Documents/skill-hub-backups/2026-10-14-workhub-project-agent-before-pull.zip`（拉取前副本）。
- 数据边界：本记录不含内网端点、同事姓名与产品名。

# m5agent WorkHub 项目数据 skill 安装与连通测试报告

## 背景

- 来源：用户要求「去 skill hub 下载那个日报系统的 skill，然后测试一下是否正常」。
- 现象或需求：内网 Skill Hub 上出现了一个面向公司项目/任务/日报/订单数据的技能，需要安装到本机并确认可用。
- 目标：完成下载、安装、内容一致性校验，并按 skill 自述的验收路径做端到端连通测试，给出可验证结论。

### 目标技能识别

Hub 目录共 19 个技能。候选与判定：

| 技能 id | 判定 |
| --- | --- |
| `workhub-project-agent` | **选中**。描述为 “Query internal WorkHub project, task, daily-report, employee-project, and order evidence”，`updatedAt 2026-10-12T08:43:03Z`（当日更新，尚未安装） |
| `weekly-report-generator` | 排除。周报生成（Outlook 邮件 → Word），且此前按用户要求不安装 |
| `m5doc-analytics-ops` | 排除。文档 MCP 日志分析，非公司项目日报系统 |

## 结论

- 状态：`PASS`（安装与四层客户端测试）
- 根因或关键判断：该 skill 是「安装即用」型——自带标准库客户端直连公司 MCP 端点，不依赖用户在 `config.toml`
  中配置 MCP 条目。因此判断其可用性只需覆盖：① 服务连通与数据新鲜度；② 确定性 SQL 查询路由；
  ③ 资源级取证读取；④ 开放式语义检索。四项均通过。
- 改动范围：仅新增本机全局 skill 目录下的一份技能副本（4 个文件）；未修改 `config.toml`，未改动 WorkHub 服务端，
  未写入任何业务数据。

## 证据

### 代码或配置

技能包结构（Hub 包与安装副本一致）：

```text
workhub-project-agent/
|-- SKILL.md
|-- agents/openai.yaml
|-- references/mcp-setup.md
`-- scripts/workhub_mcp_client.py
```

客户端关键约束（读自 SKILL.md 与 `--help`）：

- 支持 `--operation {status,search,read}`；`search` 走 SQL 或 RAG 由服务端路由并回传 `query_path`。
- `--max-chars` 取值区间为 `1000..200000`；`--limit` 为 `1..20`；`read` 单次最多 8 个资源。
- 端点可通过 `WORKHUB_MCP_URL` 覆盖；默认值写死在脚本内（本记录不复制该地址）。
- 服务只读，且明确要求不得请求或暴露 MCP 凭据。

### 执行

- 环境：Apple Silicon macOS 工作站；系统 `python3`；Skill Hub 与 WorkHub MCP 均为内网服务（端点未公开）。
- 命令（等价形式，端点与标识已脱敏）：

```bash
python3 scripts/workhub_mcp_client.py --operation status
python3 scripts/workhub_mcp_client.py --operation search --query "UID <uid> <date> 日报" --limit 3
python3 scripts/workhub_mcp_client.py --operation search --query "PID <pid> 未完成任务" --limit 3
python3 scripts/workhub_mcp_client.py --operation read --resource "task:<id>"
python3 scripts/workhub_mcp_client.py --operation search --query "<开放式的任务进展与风险问题>" --limit 3
```

- 结果：全部命令退出码 `0` 并返回可解析 JSON；无异常、无超时、无鉴权错误。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | skill 包结构完整；`diff -r` 校验 Hub 包与安装副本一致；zip 下载 HTTP `200`、6638 字节、单一顶层目录 |
| transport | `PASS` | 客户端完成 MCP `initialize` + `tools/call`，四个操作均返回结构化 JSON，无连接/鉴权错误 |
| device_response | `PASS` | 服务返回 `status=ok`、`read_only=true`、`backend=internal_rag`；`query_path` 回传 `sql`/`rag` 与服务端路由一致 |
| data_behavior | `PASS` | 确定性查询按 SQL 路由：无匹配给出已验证无匹配（0 条），有匹配返回 3 条 task 记录；`read` 按资源 ID 返回 1 条对应记录；RAG 路由返回 3 条且 `truncation=null`、`none_probability=0.03` |
| visual_or_physical | `NOT RUN` | 本任务不涉及硬件或物理量 |
| review | `PASS` | 已通读 SKILL.md 与 `references/mcp-setup.md`，并据此设计上述四层测试 |

### 明细

**① 服务连通与数据新鲜度（`status`）**

```text
status=ok  read_only=true  backend=internal_rag
counts: daily=16023  tasks=14834  projects=540  orders=1120  archives=2
kinds: archive, daily, order, project, task
freshness.latest_success: projects 当日 11:24 (+08:00)；daily 当日 03:24Z
```

**② 确定性 SQL 路由**

| 查询形态 | `query_path` | `returned` | `bounded` | `complete` | 说明 |
| --- | --- | --- | --- | --- | --- |
| `UID <uid> <date> 日报` | `sql` | 0 | true | false | 返回「结构化 SQL 直达；未调用云端召回/向量重排/JEV」+ 未找到匹配事实，属**已验证无匹配** |
| `PID <pid> 未完成任务` | `sql` | 3 | true | false | 命中 3 条 `kind=task` 记录 |

**③ 资源级取证（`read`）**

按资源 ID 读取返回 1 条 `kind=task` 记录，字段包含
`fetched_at, kind, pid, resource, source, text, tid, title, uid, version`；正文长度 65 字符（内容已脱敏，未写入本记录）。

**④ 开放式语义检索（`rag`）**

开放式「任务进展与风险」类问题被路由为 `query_path=rag`，返回 3 条记录，
`truncation=null`、`relevance.none_probability=0.03`、`judgement=ok`、`bounded=true`、`complete=false`，耗时约 4.4s。

### 客户端行为观察

- 参数校验是硬失败：`--max-chars 900` 直接以 usage 错误退出（码 `2`），不会静默截断——行为正确，但调用方需注意下限 1000。
- 未匹配场景下客户端仍返回 `query_path=sql` 的完整结构化响应，未擅自放宽为语义检索，符合 SKILL.md 的边界要求。

## 验证边界

明确没有验证的部分：

1. **原生 MCP 工具路径未测**。SKILL.md 提供可选的 `config.toml` MCP 条目；本次未添加，因此
   `mcp__workhub_project__query_project_agent` 形态未经实测。本会话工具集中确实不存在该工具，故按文档走客户端回退路径。
2. **Codex 自动加载未验证**。技能已落到全局 skill 目录，但新增/更新技能需重启 Codex App 才会被自动加载；
   重启不在本次授权范围，故该步记为 `NOT RUN`。
3. **写入能力未验证**。服务自报只读，本次也不做任何写操作。
4. **业务事实未验证**。本次仅验证通路、路由与协议字段，未对任何项目、任务或订单的业务结论背书。
5. 未做并发、压力或长稳测试。

补测条件：需要原生工具形态时，添加 MCP 条目后开新任务再跑一次同样四项；需要自动加载时，重启 Codex App 后检查
`<available-skills>` 是否列出该技能。

## 风险与回滚

- 不可逆操作：无。全程只读，未写业务数据、未改服务端配置、未改本机 `config.toml`。
- 影响面：新增 4 个文件到全局 skill 目录；不影响既有技能。
- 回滚：删除该技能目录即可；因未修改任何配置，无需其他回滚动作。
- 数据边界：本记录不含内网端点、IP、端口与任何业务正文；涉及人员姓名与任务正文的内容一律未写入。

## 复测（2026-10-12，Codex App 重启后）

### 触发与目的

首次记录把「Codex 技能自动加载」标为 `NOT RUN`（新增技能需重启 Codex App 才会被会话加载）。用户在记录
提交后重启了 Codex App，因此追加本次独立复测以关闭该未决项，并复跑功能测试以确认结果可重复。

### 复测结果

| 检查项 | 首次结果 | 复测结果 | 判定 |
| --- | --- | --- | --- |
| 技能自动加载 | `NOT RUN` | 新会话技能清单中出现 `workhub-project-agent`，来源为工作机全局 skill 目录 | `PASS`（关闭原未决项） |
| 加载副本一致性 | `PASS`（`diff -r` 无差异） | 重新从 Hub 下载后仍 `diff -r` 无差异；`SKILL.md` SHA256 `cfd312bb…`、客户端脚本 SHA256 `09913998…` | `PASS` |
| `status` | ok / read_only=true / backend=internal_rag | 一致 | `PASS` |
| 计数 | daily=16023 tasks=14834 projects=540 orders=1120 archives=2 | 完全一致 | `PASS` |
| SQL 确定性查询 | `query_path=sql`、`returned=3` | `query_path=sql`、`returned=3`，返回的 3 个资源 ID 亦一致 | `PASS` |
| `read` 取证 | `returned=1`、`kind=task` | `returned=1`、`kind=task`、`missing=[]`，字段集合一致 | `PASS` |
| freshness | daily / projects 为当日 | 快照时间未推进（上游当日尚未再同步） | 无变化，非失败 |
| 原生 MCP 工具路径 | `NOT RUN` | 仍未配置；本会话工具集中依然不存在该原生工具 | `NOT RUN` |
| 写入能力 | `NOT RUN` | 服务 `read_only=true`，未做写操作 | `NOT RUN` |

### 结论变化说明

- **状态变化**：仅「Codex 技能自动加载」由 `NOT RUN` 变为 `PASS`；首次记录的其他结论均未改变。
- 首次记录与其证据**保持原样未覆盖**；本次复测作为独立 follow-up execution 追加，
  证据见 `evidence/followup-2026-10-12-skill-autoload-and-retest.txt`。
- 复测全程只读，未写入业务数据，未做任何外部发布。

### 仍未覆盖

原生 MCP 条目形态、写入能力、并发与长稳测试，均保持未验证状态，补测条件与首次记录相同。

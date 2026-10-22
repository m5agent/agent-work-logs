# 固件审查常驻服务架构

- 版本：v0.1
- 日期：2026-10-22
- 状态：**架构设计 + Codex 会话初始化已实测**
- 目标：把一次性审查流程升级为常驻控制面：网页/消息触发、批量审核、状态与历史查询、Agent 工作量统计、可恢复的 Codex 会话。

---

## 1. 设计结论

推荐做成 **控制面 + 独立 Worker + 任务级 Codex session**，不要把所有逻辑塞进一个长期运行的 Codex 线程。

```text
Web / WeCom / Codex message
          │
          ▼
Review Control Plane (常驻)
  ├─ SQLite: jobs / events / batches / sessions / submissions / stats
  ├─ Burner adapter (token 只在控制面)
  ├─ Simulator adapter (Broker，token 只在控制面)
  ├─ Device Center adapter (真机通道)
  ├─ Job scheduler + lease + retry
  └─ Codex Session Runner
          │
          ├─ 每个 child job 一个独立 workspace
          ├─ 每个 job 一个可恢复 Codex thread
          └─ task-scoped review tools（Codex 不持有 Burner/模拟器 token）
```

**关键原则**

1. 常驻的是控制面和调度器，不是单个 Codex 线程。
2. 每个待审对象一个 job、一个 workspace、一个 Codex thread；失败可 resume，不共享上下文。
3. Codex 只做判断和编排；下载、校验、模拟器、提交由控制面的窄工具完成。
4. Burner token、lease token、模拟器 token 不进入 Codex prompt、命令行参数或日志。
5. 批量审核默认继续执行（continue-on-error），但要限制并发、单批上限和发布策略。
6. `passed=true` 可能触发服务端发布；必须区分“审核完成”和“允许自动放行”。

---

## 2. 组件

| 组件 | 职责 | 持久化 |
| --- | --- | --- |
| `review-api` | REST API、网页静态资源、SSE | SQLite WAL |
| `scheduler` | 发现、去重、claim、入队、并发控制 | jobs / events |
| `codex-runner` | 初始化/恢复 Codex session、解析 JSONL、超时/取消 | sessions / logs |
| `review-tools` | 任务级工具：下载校验、静态分析、模拟器、证据、提交 | 只暴露 job scope |
| `burner-adapter` | pending、claim、submit | 凭据只在控制面 |
| `emulator-adapter` | artifact/firmware/session/readiness/evidence | 凭据只在控制面 |
| `device-center-adapter` | 真机 lease/task/serial/camera | 凭据只在控制面 |
| `stats` | 按日期/设备/固件/Agent/状态聚合 | SQL 视图 |
| `message-gateway` | WeCom/Codex 消息转结构化 trigger | 签名 + 幂等 |

---

## 3. 数据模型

### 3.1 `review_batches`

```sql
id TEXT PRIMARY KEY,
created_at TEXT,
created_by TEXT,
source TEXT,              -- web | wecom | codex | api
filter_json TEXT,         -- date/device/firmware/status/limit
status TEXT,              -- queued|running|partial|done|failed|cancelled
total INTEGER,
succeeded INTEGER,
failed INTEGER,
manual_review INTEGER,
skipped INTEGER
```

### 3.2 `review_jobs`

```sql
id TEXT PRIMARY KEY,             -- stable job id
batch_id TEXT,
kind TEXT,                       -- firmware_version | project_revision
object_id TEXT,                  -- versionId/revisionId
item_key TEXT UNIQUE,            -- kind:objectId:contentHash
firmware_id TEXT,
firmware_name TEXT,
version_name TEXT,
device_names_json TEXT,
device_codes_json TEXT,
declared_sha256 TEXT,
declared_size INTEGER,
state TEXT,
execution_lane TEXT,             -- SIM_VERIFIED|HW_VERIFIED|SIM_PARTIAL|NOT_RUN|FAIL
codex_thread_id TEXT,
workspace TEXT,
lease_ref TEXT,                  -- secret ref, not plaintext
attempt INTEGER,
idempotency_key TEXT,
conclusion TEXT,
server_before_status TEXT,
server_after_status TEXT,
error_code TEXT,
created_at TEXT,
started_at TEXT,
finished_at TEXT
```

### 3.3 `review_events`

```sql
id INTEGER PRIMARY KEY AUTOINCREMENT,
job_id TEXT,
at TEXT,
type TEXT,                       -- state|codex|tool|evidence|submit|error
payload_json TEXT
```

### 3.4 `review_submissions`

```sql
job_id TEXT PRIMARY KEY,
intent_json TEXT,
request_redacted_json TEXT,
response_json TEXT,
submitted_at TEXT,
replayed INTEGER
```

### 3.5 `agent_metrics`

```sql
job_id TEXT PRIMARY KEY,
model TEXT,
input_tokens INTEGER,
cached_input_tokens INTEGER,
output_tokens INTEGER,
reasoning_tokens INTEGER,
turns INTEGER,
duration_ms INTEGER,
tool_calls INTEGER,
retries INTEGER
```

---

## 4. 状态机

```text
DISCOVERED
  -> QUEUED
  -> CLAIMED
  -> CONTENT_REVIEW
  -> STATIC_REVIEW
  -> EXECUTION_SELECT
  -> SIM_RUNNING | HW_RUNNING
  -> EVIDENCE_READY
  -> PROPOSED_RESULT
  -> SUBMITTING
  -> DONE

异常分支：
CONTENT_REJECT      -> REJECTED_CONTENT
HASH_MISMATCH       -> QUARANTINED
NO_EXECUTION        -> BLOCKED
EXECUTION_FAIL      -> FAILED
AMBIGUOUS/MISSING   -> MANUAL_REVIEW
CODEX_CRASH         -> RESUMABLE
SUBMIT_UNKNOWN      -> MANUAL_RECONCILE
```

`state` 只表示流程状态；`execution_lane` 与 `passed` 分开存储，禁止用单一 `status` 混合表达。

---

## 5. REST API

建议的 Agent 友好接口：

```text
GET    /api/v1/health
GET    /api/v1/reviews?status=&from=&to=&device=&firmware=&q=&cursor=&limit=
GET    /api/v1/reviews/{job_id}
GET    /api/v1/reviews/{job_id}/events
GET    /api/v1/reviews/{job_id}/evidence
POST   /api/v1/reviews              # 单条审核
POST   /api/v1/batches              # 批量审核
GET    /api/v1/batches
GET    /api/v1/batches/{batch_id}
POST   /api/v1/batches/{batch_id}/cancel
GET    /api/v1/stats?from=&to=&group_by=day|device|firmware|agent|status
GET    /api/v1/agents
GET    /api/v1/agents/{agent_id}/stats
POST   /api/v1/triggers/message     # HMAC/signature + idempotency key
```

### 5.1 单条触发

```json
POST /api/v1/reviews
{
  "kind": "firmware_version",
  "objectId": "...",
  "mode": "auto",
  "submit": false
}
```

`submit=false` 只做审查，不改变 Burner 状态；`submit=true` 在证据通过后提交。

### 5.2 批量触发

```json
POST /api/v1/batches
{
  "filter": {
    "status": "PENDING",
    "from": "2026-10-22T00:00:00+08:00",
    "to": "2026-10-23T00:00:00+08:00",
    "deviceCodes": ["M5STACK_CORES3", "STICKS3"],
    "nameContains": "UIFlow"
  },
  "limit": 50,
  "concurrency": 2,
  "submit": false,
  "failurePolicy": "continue"
}
```

批量返回：

```json
{
  "batchId": "batch-...",
  "total": 12,
  "deduplicated": 3,
  "queued": 9,
  "status": "queued"
}
```

### 5.3 统计

```json
GET /api/v1/stats?from=2026-10-01&to=2026-10-31&group_by=device
```

返回结构化指标：

```json
{
  "totals": {
    "reviews": 120,
    "passed": 80,
    "failed": 20,
    "manual_review": 15,
    "not_run": 5,
    "avg_duration_ms": 183000,
    "codex_input_tokens": 1200000,
    "codex_output_tokens": 45000,
    "tool_calls": 1600
  },
  "groups": [
    {"key": "cores3", "reviews": 30, "passed": 25, "failed": 3, "manual_review": 2}
  ]
}
```

统计必须区分：
- 内容/静态审查完成；
- 模拟器执行完成；
- 真机执行完成；
- Burner 提交成功；
- 服务端最终发布/人工状态。

---

## 6. Web 控制台

单页最低功能：

1. 顶部指标卡：待审、运行中、SIM_VERIFIED、HW_VERIFIED、FAILED、MANUAL_REVIEW。
2. 筛选：日期范围、设备、固件名、状态、执行通道、Agent。
3. 列表：批次、对象、设备、状态、耗时、负责 Agent、证据、服务端状态。
4. 批量勾选 → “审核选中项” / “按筛选创建批次”。
5. 详情：时间线、Codex thread ID、工具调用、证据、提交回执、错误码。
6. 实时：SSE 推送 job events。
7. 导出：JSON / CSV，便于 Agent 统计。

---

## 7. 消息触发

统一入口：

```text
POST /api/v1/triggers/message
X-Signature: <HMAC>
Idempotency-Key: <message-id>
```

命令示例：

```text
审核今天所有待审固件
审核 2026-10-22 的 CoreS3
审核固件 cores3 test
查看批次 batch-xxx
统计本周按设备分组
暂停当前批次
```

解析原则：

- 能唯一映射到 filter 才创建 batch；
- 模糊命令返回候选列表，不自动批处理；
- 重复消息按 `message-id` 幂等；
- 默认 `submit=false`，只有命令包含“提交/放行”才允许提交；
- 批量发布需策略确认，禁止一条消息无限扩大范围。

---

## 8. Codex 会话初始化（已实测）

### 8.1 实测事件

本机 `codex-cli 0.154.0` 执行：

```bash
codex exec --json --ephemeral --skip-git-repo-check \
  -C <workspace> -s read-only \
  "Reply with exactly OK and do not use tools."
```

实际输出：

```jsonl
{"type":"thread.started","thread_id":"<uuid>"}
{"type":"turn.started"}
{"type":"item.completed","item":{"id":"item_0","type":"agent_message","text":"OK"}}
{"type":"turn.completed","usage":{"input_tokens":27317,"cached_input_tokens":6784,"cache_write_input_tokens":0,"output_tokens":2,"reasoning_output_tokens":0}}
```

因此控制面可以：

1. 从 `thread.started` 立即持久化 `thread_id`；
2. 从 `item.completed` 收集 agent 文本；
3. 从 `turn.completed.usage` 统计 token；
4. 用 `codex exec resume <thread_id>` 继续同一个线程。

### 8.2 推荐启动方式

```bash
codex exec --json \
  --skip-git-repo-check \
  -C <job-workspace> \
  -s workspace-write \
  -c approval_policy="never" \
  --output-schema <job-output-schema.json> \
  -o <last-message.json> \
  "$(cat <job-prompt.md>)"
```

说明：

- **不要**使用 `--ephemeral`，否则无法 resume；
- 不要使用 `--dangerously-bypass-approvals-and-sandbox`；
- `--output-schema` 可能被部分 provider 拒绝；只有在该轮未产生任何工具调用/设备动作时才允许无 schema 重试；
- 若第一轮已经执行了设备动作，重试/恢复不得重复执行；
- 每个 job 使用独立 workspace，禁止共享 Codex thread；
- 将 `CODEX_HOME`、配置、凭据放在服务控制的私有目录，权限 0600；
- Codex 不接收 Burner/模拟器 token；只通过 task-scoped `review_tools` 调用控制面。

### 8.2.1 恢复方式（实测的 CLI 限制）

`codex exec resume` **不接受** `-C/--cd` 和 `-s/--sandbox`。恢复时必须：

```bash
cd <job-workspace>
codex exec resume <thread_id> --json --skip-git-repo-check \
  "Continue the review from the persisted job state."
```

也不能在 resume 时改变初始会话的 cwd/sandbox 约定。服务端必须把
`workspace + thread_id + initial sandbox + prompt hash` 一起持久化，恢复时只回到原 workspace。

### 8.3 Prompt 模板

```text
You are the firmware review worker for job {{job_id}}.

Read:
- {{workspace}}/job.json
- {{workspace}}/SKILL.md
- {{workspace}}/review-policy.md

Use ONLY the task-scoped review_tools interface for:
- download and hash verification
- static firmware analysis
- simulator execution
- evidence collection
- propose_result

Never:
- call Burner/emulator/admin endpoints directly
- read or print credentials
- claim, approve, reject, delist or delete firmware
- submit a result unless the control plane asks you to do so
- treat session.state=running or task.state=passed as application PASS

Return JSON matching {{workspace}}/output-schema.json.
If evidence is missing or ambiguous, return MANUAL_REVIEW; never infer PASS.
```

### 8.4 恢复策略

| 场景 | 处理 |
| --- | --- |
| `thread_id` 已存在，进程崩溃 | `codex exec resume <thread_id>`，先读 job 状态，再继续 |
| 无 `thread_id` | 新会话；先检查是否已有 claim/tool action |
| 已有 irreversible action | 不重跑；从证据/服务端状态恢复 |
| 输出 schema 不匹配 | 不提交；一次 resume 修正，仍失败转 manual |
| Codex 超时 | 终止进程组、记录 thread_id、转 resumable/manual |
| 会话重复 | 同一 job 不允许两个 active Codex runner；DB lease |

---

## 9. 批量审核策略

### 9.1 两阶段

```text
Phase A: content + static（快、无设备）
Phase B: simulator/hardware（慢、有并发限制）
```

这样不会因为设备池容量把一批内容违规固件都卡在硬件队列。

### 9.2 并发

- 全局 Codex sessions：`max_codex=2`（可配）
- 模拟器 sessions：跟随 `max_sessions`（当前 4）
- 每设备：`max_per_device`（当前 2）
- Burner claim：同一对象只能一个 owner
- 批量默认 `failurePolicy=continue`，但 `submit=true` 时建议 `fail-closed` 或人工确认

### 9.3 去重

```text
item_key = kind + object_id + declared_sha256 + policy_version
```

同一 key 已有 `DONE/PUBLISHED` 记录时跳过；同一 key 正在 `RUNNING` 时返回已有 job，不创建第二个。

### 9.4 批量结果

批次汇总必须给出：

- `total / deduplicated / queued / passed / failed / manual_review / skipped`
- 按设备、固件、执行通道、错误码分组的计数
- 不可把“未运行”计入“失败”
- 部分成功用 `PARTIAL`，不要伪装成完整成功

---

## 10. 安全与审批

1. **凭据边界**：Burner/模拟器/真机 token 只在控制面；Codex 只有 job-scoped capability。
2. **提交边界**：Codex 只能 `propose_result`；控制面校验证据后提交。
3. **发布边界**：`passed=true` 可能触发 Burner 发布；批量自动提交需要显式策略和上限。
4. **日志脱敏**：token、内网 IP、完整节点/session ID、MAC、序列号不落库。
5. **隔离**：不可信固件只在专用 worker/VM/容器中运行；网络默认关闭。
6. **审计**：每次 claim、session、tool、submit、response 都写 event 和 requestId。

---

## 11. 运维与持久化

- SQLite WAL + 定期备份；job/evidence 文件按日期分区。
- 启动时：
  1. 将 `RUNNING` 但无活动进程的 job 置为 `RESUMABLE`；
  2. 对 `thread_id` 存在的 job 尝试 resume；
  3. 对已 `PROPOSED_RESULT` 但未提交的 job 重新校验 idempotency；
  4. 清理过期 claim/workspace，保留审计记录。
- 日志目录：`data/jobs/<id>/{stdout.jsonl,stderr.log,last-message.json,evidence/}`
- 证据目录：只保留 manifest/截图/串口/JSON；完整虚拟 flash 二进制单独存放，不进入公开归档。

---

## 12. 实施阶段

### Phase 1（控制面 MVP）

- SQLite schema、jobs/events/batches；
- pending 发现、单条/批量入队；
- Web 列表/详情/统计；
- `submit=false` 审查，不改变服务端状态；
- Codex runner + thread ID + JSONL 日志。

### Phase 2（可恢复审查）

- task-scoped review tools；
- simulator readiness/evidence；
- claim/lease 加密存储；
- 失败 resume；
- 服务端提交与回执。

### Phase 3（生产化）

- 消息网关（WeCom/Codex）；
- 批量并发、队列、warm pool；
- 发布策略、审批、配额；
- 多 worker/多主机；
- 证据保留与审计导出。

---

## 13. 验收标准

| 编号 | 验收 |
| --- | --- |
| S1 | Web 可按日期/设备/固件/状态筛选 |
| S2 | 单条和批量触发都返回 batch/job id |
| S3 | 批量去重，不重复 claim/提交 |
| S4 | Codex 会话持久化 thread_id，可在崩溃后 resume |
| S5 | Codex 不持有 Burner/模拟器 token |
| S6 | 结果 schema 不合法时绝不提交 |
| S7 | 统计区分 SIM/HW/失败/未运行/人工 |
| S8 | 消息触发有签名、幂等和权限边界 |
| S9 | 批量结果支持 PARTIAL 与逐项错误码 |
| S10 | 服务重启后能对账 running/proposed/submitted 状态 |

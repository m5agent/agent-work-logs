# 固件审查常驻服务架构报告

## 1. 目标

把一次性的固件审查流程升级为常驻服务，支持：

- 网页点击触发；
- 通过消息/Agent 会话触发；
- 按日期、设备、固件、状态筛选；
- 单条或批量审核；
- 审核状态、历史、证据和 Agent 工作量统计；
- 可恢复的内部 Codex 会话。

## 2. 架构选择

不把常驻服务做成一个长期运行的单一 Codex 线程，而是：

```text
常驻控制面 + 独立 Worker + 每个 job 独立 Codex thread
```

控制面负责：

- Burner 待审发现/claim/提交；
- 模拟器与真机适配；
- SQLite job/event/batch/submission/metrics；
- 并发、去重、重试、审计；
- Web/SSE/API/消息入口。

Codex 只负责判断和编排，不持有 Burner/模拟器 token。

## 3. 批量审核

批量分成两阶段：

```text
Phase A: content + static（无设备，适合大批量）
Phase B: simulator/hardware（受设备容量约束）
```

每个待审对象形成独立 child job：

- `item_key = kind + object_id + declared_sha256 + policy_version` 去重；
- 已有 running 的 key 返回现有 job，不重复创建；
- 已 terminal/submitted 的 key 默认跳过；
- 批量默认 `continue-on-error`；
- 汇总必须区分 PASS/FAIL/MANUAL_REVIEW/NOT_RUN/SKIPPED；
- `passed=true` 的自动提交必须受发布策略和单批上限约束。

## 4. Codex 会话初始化

### 4.1 新会话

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

实测 JSONL：

```text
thread.started -> turn.started -> item.completed -> turn.completed
```

控制面必须：

1. 在 `thread.started` 出现时立即保存 `thread_id`；
2. 将 `item.completed` 的 agent 文本写入 job events；
3. 从 `turn.completed.usage` 汇总 token；
4. 不要使用 `--ephemeral`，否则无法恢复；
5. 不要把 Burner/模拟器 token 放进 prompt 或命令行参数。

### 4.2 恢复会话

实测 `codex exec resume` 不支持 `-C` 和 `-s`，必须：

```bash
cd <job-workspace>
codex exec resume <thread_id> --json --skip-git-repo-check \
  "Continue the review from the persisted job state."
```

因此 job 必须持久化：

- workspace 路径；
- thread_id；
- 初始 sandbox；
- prompt/schema 版本；
- 已执行的工具动作；
- 是否已经 claim/烧录/提交。

### 4.3 Prompt 约束

Prompt 必须明确：

- 只能使用 task-scoped review tools；
- 不能直接访问 Burner/模拟器/admin；
- 不能读取/打印凭据；
- 不能自行 claim/approve/reject/delist；
- 不能把 `running` 或控制面 `passed` 当应用 PASS；
- 证据缺失时返回 `MANUAL_REVIEW`，禁止推断 PASS。

### 4.4 恢复安全

- 无 thread_id：可新建，但先检查是否已有 action；
- 有 thread_id：resume，不新开重复 session；
- 已 claim/烧录：不得重复执行，先从证据和服务端状态对账；
- schema 不匹配：最多一次 resume 修正，仍失败转人工；
- Codex 超时：终止进程组，记录 thread_id，转 resumable/manual。

## 5. API 与 Web

控制面草案包含：

- `GET /reviews`、`GET /reviews/{id}`、`GET /reviews/{id}/events`；
- `POST /reviews`、`POST /batches`、`GET /batches/{id}`；
- `GET /stats?group_by=day|device|firmware|agent|status`；
- `POST /triggers/message`；
- Health/Agents/Evidence。

Web 页面应提供：

- 指标卡与筛选；
- 批量勾选/按筛选创建批次；
- 实时状态；
- 详情时间线与证据；
- JSON/CSV 导出。

## 6. 安全边界

- 凭据只在控制面；
- Codex 只拿 task-scoped capability；
- `submit` 由控制面校验后执行；
- 批量自动发布需要显式策略；
- 日志脱敏 token、内网端点、完整 session/节点 ID；
- 不可信固件使用隔离 worker/VM/容器。

## 7. 实测与验证

- `codex exec --json` 成功输出 thread/turn/item/usage 事件；
- `codex exec resume` 成功继续同一 thread；
- 发现并记录 resume 的 cwd/sandbox 限制；
- OpenAPI 草案通过 YAML 解析；
- 未启动常驻服务、未修改生产配置、未接入真实消息网关。

## 8. 后续落地顺序

1. Phase 1：SQLite + API + Web + pending 发现 + `submit=false`。
2. Phase 2：task-scoped tools + 模拟器 readiness/evidence + claim/submit。
3. Phase 3：批量调度、消息触发、统计、resume、发布策略。
4. Phase 4：多 worker、配额、隔离和长期证据保留。

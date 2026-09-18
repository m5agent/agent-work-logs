# agent 中心 同一任务并发执行：根因与修复报告

## 背景

- 来源：工程师对任务 `85e5691d-d370-455f-90f5-566f585904c9` 追加「继续」后，控制台报
  `thread/resume failed: ... already has an active writer (code -32600)`
- 目标：找出为什么在审批通过后仍失败，并让「批准进行中的审批」不再破坏任务

## 结论

- 状态：`PASS`（并发缺陷已定位、修复、测试并在线上验证）
- 根因：审批决定会 `enqueue_task()`，而请求审批的那一轮 Codex 仍在运行；两个 Worker 执行同时
  resume 同一个 Codex thread，第二个被 Codex 以 `already has an active writer` 拒绝。三次冲突被当成
  普通 Turn 失败消耗掉 repair 迭代。
- 改动范围：`backend/app/services/task_runs.py`（新增 Redis 运行租约）、`backend/app/worker.py`
  （`run_task` 取租约/释放、瞬时冲突重新入队、结束后对终态提前返回）、
  `backend/tests/test_worker.py` + `backend/tests/test_task_runs.py`（新增 6 个测试）、
  文档 `docs/plans/2026-09-18-task-run-lease.md`、`AGENTS.md`、`CHANGELOG.md`、
  `docs/architecture.md`、`README.md`。

## 证据

### 代码或配置

```text
run_task():
  lease = task_runs.acquire(task_id)          # Redis SET NX EX(P4_MAX_TASK_SECONDS+300)
  if lease is None: re-enqueue(delay=5s); return
  try: _run_task_locked(task_id)
  finally: task_runs.release(task_id, lease)  # compare-and-delete

_run_codex() 失败且摘要包含 "already has an active writer"/"thread-store conflict":
  → 记录 task.retry_deferred、重新入队，不消耗 repair 迭代、不把任务判失败
```

### 执行

- 事件时间线（UTC）：10:14:17 第一轮开始 → 10:14:52 请求烧录审批 → 10:15:05 工程师批准并二次入队
  → 10:15:05/28/52 三次 `already has an active writer` → 10:15:57 第一轮结束；`device_operations`
  与 `deliveries` 均为 0 行。
- 线上验证：任务 `28d4fff2-100c-445b-b123-fa72c9f69846` 运行中注入重复入队，运行租约
  `EXISTS=1`；结束后任务 `succeeded`、`task_turns` 1 行、只有一次 `task.started`、无 writer 冲突、
  租约 `EXISTS=0`。
- 门禁：`./manage.sh test` → `129 passed`、Ruff 全过、前端 `13 passed` + build、Alembic 正常、
  凭据扫描无命中。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | `./manage.sh test` 全量门禁 |
| transport | NOT RUN | 不涉及串口/总线 |
| device_response | NOT RUN | 未执行真实烧录（需针对具体节点授权） |
| data_behavior | PASS | 重复入队被租约挡住：1 个 turn、1 次 task.started、无 writer 冲突 |
| visual_or_physical | NOT RUN | 未做实机视觉验证 |
| delivery | NOT RUN | 未创建 GitLab MR |
| review | PASS | 租约只做并发串行化，不改变审批策略与控制面状态语义 |

## 验证边界

- 没有在真实设备上重放「批准进行中的烧录审批」，但本次验证覆盖同一并发缺陷（重复入队 → 并发 resume）。
- 用户的原始任务没有受控 firmware 制品（未通过 `build_project` 构建），且未配置 device node / IDF /
  target / `delivery_mode`，所以即使审批通过也没有可执行的烧录与交付路径；这属于任务配置问题，不是本次缺陷。
- 通用 `request_approval` 允许 Agent 申请无法执行的审批（缺少受控制品），执行路径会拒绝，但审批记录会
  误导工程师；列为后续评估项。

## 风险与回滚

- 风险：租约引入 Redis 依赖（Worker 已依赖 Redis 做派发）；Redis 不可用时租约 fail-open，仍保留瞬时冲突
  重试路径。租约只决定“谁在跑”，不替代 PostgreSQL 状态与审批记录。
- 回滚：还原 `backend/app/services/task_runs.py` 与 `backend/app/worker.py` 改动并重启 API/Worker；
  无 schema 与数据迁移，残留租约会在 TTL 后自然过期。

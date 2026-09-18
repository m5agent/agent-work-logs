# agent 中心 同一任务并发执行导致的 Codex thread 冲突与修复

- 日期：`2026-09-18`
- 结果：`PASS`（根因定位、修复、单元测试、线上验证）
- 工作类型：`service_debug` + `code_change`
- 问题来源：工程师任务 `85e5691d-d370-455f-90f5-566f585904c9`——点「继续」后报
  `thread/resume failed: ... already has an active writer (code -32600)`
- 源码版本：`device-test-agent` 工作区（`eebbbbd` 之后的未提交改动 + 本次修复）
- 环境：Apple Silicon macOS 工作站；host 模式；本机 Codex CLI `0.154.0`

## 结论

报错不是设备、Git 或模型问题，而是**同一个任务被两个 Worker 执行同时驱动**：

1. 工程师在 10:14:16Z 追加「继续」，第一轮 Codex 从 10:14:17Z 开始跑；
2. 这一轮内 Agent 在 10:14:52Z 请求了烧录审批；
3. 工程师在 10:15:05Z 点了「批准」，审批接口把任务置 `queued` 并**再次入队**；
4. 但第一轮 Codex 直到 10:15:57Z 才结束，于是第二次执行去 resume 同一个 thread；
5. Codex 拒绝第二个 writer：`already has an active writer (code -32600)`，这三次冲突又被当作普通失败
   消耗掉了 repair 迭代。

修复（`P4` 侧并发保护）：

- 新增 Redis 运行租约 `p4:task-run:<task-id>`（owner token + TTL）：`run_task` 先取租约，取不到就延迟
  5 秒重新入队并返回，绝不并发碰同一个任务。
- Codex 返回 `already has an active writer` / `thread-store conflict` 时按**瞬时冲突**处理：记录
  `task.retry_deferred` 事件、重新入队，不再消耗 repair 迭代。
- 一轮结束后遇到 `waiting_approval` / `failed` / `cancelled` 一律提前返回，避免被拒绝或取消的任务继续
  进入 build / device 阶段。

## 关键证据

- 事件时间线：`evidence/incident-timeline.txt`（审批、二次入队、三次 writer 冲突、最终状态）。
- 修复后线上验证：`evidence/lease-verification.txt`——任务运行中注入重复入队，运行租约被持有
  （`EXISTS=1`），任务只产生 1 个 turn、1 次 `task.started`，无 writer 冲突，任务 `succeeded`，
  租约随后释放（`EXISTS=0`）。
- 门禁：`./manage.sh test` → 后端 `129 passed`（含新增 3 个 worker 测试 + 3 个租约测试）、
  Ruff `All checks passed!`、前端 `13 passed` + build、Alembic 迁移与凭据扫描正常。

## 文件

- `report.md`：完整报告
- `run.json`：机器可读记录
- `evidence/incident-timeline.txt`、`evidence/lease-verification.txt`、`evidence/manage-test-summary.txt`

## 未覆盖项

- **未重放真实烧录审批**：设备变更需要针对具体节点的单独授权；本次验证的是同一个并发缺陷。
- **该任务本身没有可执行的受控烧录路径**：任务没有配置 device node / IDF / target / `delivery_mode`，
  Agent 用本机 shell 构建（未经 `build_project`），因此没有受控 firmware 制品，`device_operations`
  与 `deliveries` 都是 0 行。要真正烧录与交付 GitLab 链接，需要按模板提交带这些字段的任务。
- **通用 `request_approval` 允许创建无法执行的审批**：Agent 可以自行声明参数请求审批，即使没有
  firmware 制品；执行路径仍会要求受控制品，但审批记录本身会误导工程师。列为待评估项。
- **容器 `broker` 模式未实跑**：租约与执行模式无关，但未在容器模式验证。

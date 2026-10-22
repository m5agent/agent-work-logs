# 固件审查常驻服务架构与 Codex 会话初始化

- 日期：`2026-10-22`
- 结果：`PASS`（架构设计 + Codex exec/resume 探针）
- 工作类型：`report`
- 目标：把一次性审查升级为常驻控制面，支持网页/消息触发、批量审核、状态历史与 Agent 统计
- 状态：**设计完成；常驻服务尚未启动/未修改生产配置**

## 结论

建议采用“常驻控制面 + 独立 Worker + 每 job 独立 Codex thread”的架构：

- SQLite 持久化 batch/job/event/submission/metrics；
- 控制面持有 Burner、模拟器、真机凭据；
- 每个待审对象一个 workspace、一个 Codex thread；
- Codex 只通过 task-scoped review tools 操作，不持有全局 token；
- 批量采用两阶段：内容/静态先跑，模拟器/真机后跑；
- `passed=true` 可能触发发布，必须和“审查完成”分开记录；
- 服务重启后通过 thread_id resume，不重复 claim/烧录/提交。

## Codex 会话初始化实测

`codex exec --json` 实测事件序列：

```text
thread.started -> turn.started -> item.completed -> turn.completed
```

可从 `thread.started.thread_id` 立即持久化线程 ID，从 `turn.completed.usage` 统计 token。
`codex exec resume <thread_id> --json --skip-git-repo-check` 实测可继续同一会话。

实测限制：

- `resume` 不接受 `-C/--cd` 和 `-s/--sandbox`；
- 恢复时必须先 `cd` 到原 workspace；
- 非 Git workspace 需显式 `--skip-git-repo-check`；
- 第一轮不应使用 `--ephemeral`，否则无法恢复。

## 交付物

- `design/REVIEW_SERVICE_ARCHITECTURE.md`：完整架构、状态机、API、批量策略、安全边界
- `design/review-service.openapi.yaml`：控制面 API 草案（11 path）
- `evidence/codex-session-probe.summary.json`：exec/resume 事件与 token usage（thread id 已脱敏）

## 未覆盖项

- 常驻进程尚未启动；
- 未接入生产 Burner token、模拟器 token 或 Web/WeCom webhook；
- 未实现真实批量调度器与数据库迁移；
- 未修改现有生产配置。

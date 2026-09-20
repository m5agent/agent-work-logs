# agent 中心 续用会话输出 schema 不匹配：根因与修复

## 背景

- 来源：工程师对任务 `85e5691d-d370-455f-90f5-566f585904c9` 追加「继续」后失败（2026-09-20 01:06Z）
- 现象：日志中大量 `WARN` 后紧接
  `Error: turn/start: turn/start failed: failed to submit turn input: ActiveTurnOutputSchemaMismatch (code -32603)`
- 目标：确认真正的失败原因，并让续用会话稳定运行

## 结论

- 状态：`PASS`
- 根因：学习到的"该 provider 不支持结构化输出"缓存只有 6 小时 TTL；过期后 Broker 在 **resume** 时又传
  `--output-schema`，而该 thread 现存 turn 是无 schema 的，app-server 拒绝 `turn/start`。
- 改动范围：`backend/app/host_broker.py`（schema 只在建会话时请求；`structured` 贯穿 streaming/buffered；
  降级判定识别 stderr 中的 schema 不匹配）、`backend/tests/test_host_broker.py`（续用不带 schema 断言 +
  schema 不匹配降级测试）、文档 `docs/plans/2026-09-20-resume-output-schema.md`、`AGENTS.md`、
  `CHANGELOG.md`、`docs/architecture.md`。

## 证据

### 代码或配置

```text
run_codex():
  cached     = _structured_output_known_unsupported()        # 6h TTL
  structured = not cached and not request.session_id          # 只有建会话才带 --output-schema
  run        = _start_codex(..., structured=structured)
  → _stream_codex(..., structured=structured) / _buffered_codex_response(..., structured=structured)

_should_retry_without_schema():
  失败 + 未超时 + (stdout 结构化拒绝标记 或 stderr schema 不匹配标记) + 未产生任何 item
```

### 执行

- 报错解析：噪声 5 类；真正失败 1 条；缓存 `age_s≈142718`（TTL 21600）；thread 尾部存在 aborted turn。
- 线上同构验证：只读任务第一轮成功并刷新缓存 → `learned_at` 回拨 7 小时 → 追加消息 resume →
  `succeeded`，resume 执行无 `codex.error` / `codex.turn.failed` / `codex.structured_output_unsupported`，
  `SchemaMismatch` 计数 0，`task_turns` 两条均为 completed。
- 门禁：`./manage.sh test` → 后端 `130 passed`、Ruff 全过、前端 `13 passed` + build、Alembic 正常、
  凭据扫描无命中。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | `./manage.sh test` 全量门禁 |
| transport | NOT RUN | 不涉及串口/总线 |
| device_response | NOT RUN | 未执行实机动作 |
| data_behavior | PASS | 缓存过期后 resume 不再请求 schema 且 turn 正常完成 |
| visual_or_physical | NOT RUN | 不适用 |
| delivery | NOT RUN | 未创建 GitLab MR |
| review | PASS | schema 只影响最终消息形状；重试仍要求失败尝试未产生任何 item |

## 验证边界

- 未代工程师重跑其任务；用同构只读任务验证了同一路径。
- 该任务本身没有受控 firmware 制品与交付配置，resume 成功也不等于已完成烧录与交付。
- 容器 `broker` 模式未实跑。
- provider 仍拒绝 `response_format`；本次是让流程在其前提下稳定降级。

## 风险与回滚

- 风险：续用会话不再请求 schema，最终消息由 Broker 从文本中解析 JSON（既有 `_unstructured_outcome`
  路径，非法 JSON 会降级为 `partial`）；新会话仍按原逻辑探测 schema。
- 回滚：还原 `backend/app/host_broker.py` 并重启 Host Broker；无 schema 与数据迁移。

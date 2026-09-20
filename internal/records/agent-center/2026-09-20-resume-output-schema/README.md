# agent 中心 续用会话时重新申请输出 schema 导致 turn/start 失败

- 日期：`2026-09-20`
- 结果：`PASS`（根因定位、修复、单元测试、线上同构复现验证）
- 工作类型：`service_debug` + `code_change`
- 问题来源：任务 `85e5691d-d370-455f-90f5-566f585904c9` 追加「继续」后失败
- 源码版本：`device-test-agent` 工作区（`eebbbbd` 之后的未提交改动 + 本次修复）
- 环境：Apple Silicon macOS 工作站；host 模式；本机 Codex CLI `0.154.0`

## 结论

日志里那一串 `WARN`（skill 图标 `..`、`Unknown model gpt-5.6-luna`、featured plugins 401、
`defaultPrompt[0]` 超长）都是噪声，真正的失败只有最后一行：

```text
Error: turn/start: turn/start failed: failed to submit turn input:
  ActiveTurnOutputSchemaMismatch (code -32603)
```

根因：这条 thread 的第一个 Turn 请求过 `--output-schema`，provider 拒绝后 Broker 改成无 schema 并缓存
"该签名不支持 schema" **6 小时**；缓存过期（线上已过 39.6 小时）后，下一次 **resume** 又带上了
`--output-schema`，而 thread 现存 turn 是无 schema 的，于是 app-server 拒绝启动新 turn。这个错误只出现在
stderr，原有降级判定只看 stdout 事件，所以没有回退成无 schema 重试，任务直接失败。

修复：

1. `run_codex` 只在**创建会话**的那一次运行里请求 schema
   （`structured = not cached and not request.session_id`），续用会话保持首次 turn 的输出契约，结果照旧从
   最终消息解析；`structured` 决策贯穿 streaming / buffered 两条返回路径，`codex.structured_output`
   与实际请求保持一致。
2. `_should_retry_without_schema` 增加 app-server 的 schema 不匹配标记（stderr），即使将来再遇到同类错误
   也会降级为一次无 schema 重试，而不是把任务判失败。

## 关键证据

- 报错解析与噪声清单：`evidence/error-analysis.txt`（含 `structured-output.json` 的签名/时间与 6 小时 TTL）。
- 线上同构验证：`evidence/resume-verification.txt`——
  新建只读任务 → 第一轮成功并刷新缓存 → 把 `learned_at` 回拨 7 小时模拟 TTL 过期 → 追加消息触发 resume
  → **succeeded**，resume 那次执行只有 `thread.started / turn.started / items / turn.completed`，
  没有 `structured_output_unsupported`，全任务 `SchemaMismatch` 计数 0。
- 门禁：`./manage.sh test` → 后端 `130 passed`、Ruff `All checks passed!`、前端 `13 passed` + build、
  Alembic 迁移与凭据扫描正常。

## 文件

- `report.md`：完整报告
- `run.json`：机器可读记录
- `evidence/error-analysis.txt`、`evidence/resume-verification.txt`、`evidence/manage-test-summary.txt`

## 未覆盖项

- **未重新执行工程师那条任务**：`85e5691d-…` 由工程师自行决定何时继续；本次修复已用同构任务验证。
- **该任务仍缺受控 firmware 制品与交付配置**：任务没有 repo / IDF / target / device / `delivery_mode`，
  且固件是本机 shell 构建的；即使 resume 成功，也不会自动烧录或创建 GitLab MR。
- **容器 `broker` 模式未实跑**：只验证了 host 模式与固定镜像 CLI 的配置接受性。
- **provider 依旧拒绝 `response_format`**：本次修复是让流程在该前提下稳定降级，不是让 provider 支持 schema。

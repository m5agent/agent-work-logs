# agent 中心 无人值守 goal 模式与对话渲染优化 报告

## 背景

- 来源：工程师对 agent 中心控制台的三条反馈（2026-09-18）：
  1. 希望任务默认进入 goal 模式、尽量不再二次询问工程师，因为工程师提交任务后就离开控制台；
  2. 对话里的 Markdown 是直接显示的，排版不可读；且 `Codex 结果` 面板与对话内容重复；
  3. 中文输入法组词时按回车本意是上屏，控制台却直接发送了消息。
- 目标：在不放宽审批与设备/Git 写权限边界的前提下，让任务尽量一次跑完；让对话可读且不重复；
  让输入法回车不误发送。
- 约束：`/api/v1` 路径、任务状态机、SSE 事件 ID、报告产物名、Host Broker 请求 schema 均不变；
  不引入新的前端运行时依赖；不新增任何凭据或内网端点。

## 结论

- 状态：`PASS`（代码 + 测试 + 构建 + 渲染复核）。真实任务端到端行为与部署为 `NOT RUN`。
- 关键判断：
  - “二次询问”不是审批机制产生的，而是 Codex 在无人值守场景下停下来提问。因此修复点在
    任务提示词与 Codex goal 模式，而不是审批策略。
  - Codex 的 `features.goals` 在 host CLI `0.154.0` 与固定镜像 CLI `0.147.0` 上都是稳定特性；
    容器命令带 `--strict-config`，用配置形式 `-c features.goals=true`（已知键）比 `--enable
    goals`（未知特性会硬失败）更安全。
  - 对话重复显示的根因是控制台同时渲染了对话区与 `task.result.codex.outcome.summary`，两者是
    同一段最终回复。
- 改动范围：
  - 后端：`backend/app/config.py`（`codex_goal_mode`）、`backend/app/host_broker.py`
    （`_codex_goal_mode_args()` 注入 host/容器 Codex 命令）、`backend/app/worker.py`
    （`UNATTENDED_PREAMBLE` + `_prompt()`）。
  - 前端：新增 `frontend/src/markdown.ts`、`frontend/src/MarkdownView.tsx`；`App.tsx` 接入
    Markdown、删除重复面板、输入法回车判断；`utils.ts` 新增 `shouldSubmitOnEnter()`；
    `styles.css` 新增 `.markdown` 样式。
  - 运维：`manage.sh doctor` 增加 goal 特性校验；`.env.example`、`README.md`、`AGENTS.md`、
    `docs/deployment.md`、`CHANGELOG.md`、`docs/plans/2026-09-18-*.md` 同步说明。
  - 顺带修复了本次门禁暴露的历史 ruff 问题（import 顺序、超长行、未用 import、内部发布器
    `S603`/测试 `S607` 的显式豁免）。

## 证据

### 代码或配置

```text
host:      codex exec --json --approve-for-me -c sandbox_workspace_write.network_access=true
           --cd <workspace> -c features.goals=true ...
container: codex exec --ignore-user-config --strict-config --json --sandbox danger-full-access
           --cd /workspace [...] -c features.goals=true -c model="..." ...
prompt:    UNATTENDED_PREAMBLE + 原有任务上下文（含 create_goal 指令与 partial/completed 判据）
前端:      parseMarkdown()/parseInline() → Markdown 组件；shouldSubmitOnEnter() 判定发送
```

### 执行

- 环境：Apple Silicon macOS 工作站，host 模式（PostgreSQL/Redis/API/Worker/Web 在 Compose，
  Codex 用本机 CLI）。
- 命令与结果：
  - `./manage.sh test` → 后端 `123 passed, 2 warnings in 29.96s`；ruff `All checks passed!`；
    前端 `Test Files 3 passed / Tests 13 passed`，`vite build` 正常；Alembic
    `upgrade → check → downgrade` 正常；凭据扫描无命中。
  - `./manage.sh doctor` → `doctor: host Codex, CODEX_HOME, Docker, Compose, and configuration
    are available`（含新增 goal 特性校验）。
  - 渲染复核：用真实组件（`markdown.ts`、`MarkdownView.tsx`、`styles.css`）离线渲染示例对话，
    并在 Chrome 中实看；静态 DOM 见 `evidence/console-preview-dom.html`。
  - 配置复核：`evidence/runtime-config-check.txt` 记录改动后 `_codex_goal_mode_args()` 的实际
    返回值、任务提示词开头，以及 host CLI 对 `-c features.goals=true` 的启动期接受情况。
  - 负例：用不声明 `goals` 的桩 CLI 跑同一段校验逻辑 → 会以退出码 69 失败并给出
    `P4_CODEX_GOAL_MODE=false` 提示。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | `./manage.sh test`：后端 pytest 123 passed、ruff、前端 typecheck/Vitest/build、Alembic 迁移与凭据扫描 |
| transport | NOT RUN | 本次不涉及串口/总线/设备链路 |
| device_response | NOT RUN | 本次不涉及实机 |
| data_behavior | NOT RUN | 未提交真实任务观察 goal 模式与对话投影的端到端行为 |
| visual_or_physical | PASS | 离线渲染工程 + 浏览器实看对话 Markdown 排版；输入法回车判定单测覆盖 |
| review | PASS | 变更与边界经自查：审批策略、SSE、状态机、产物名均未改动 |

## 验证边界

- 真实任务端到端未验证：goal 模式是否真的让模型不再追问，属于模型行为，需要提交一条真实任务
  并观察到底；本记录只证明配置与提示词已按预期注入。
- 未部署：运行中的控制面仍在旧代码上，验证结果来自工作区代码的本地测试；部署需单独授权。
- 容器模式未实测：只验证了固定 CLI 版本对 `features.goals` 的接受性，没有真实启动容器 Codex。
- 未附 patch：改动与既有未提交改动混在同一工作区，无法干净分离。

## 风险与回滚

- 不可逆操作：无。本次没有刷机、供电、Git 写或数据迁移。
- 风险：
  - 若未来 Codex 版本移除 `goals`，`--strict-config` 会让容器任务启动失败；`doctor` 前置检查与
    `P4_CODEX_GOAL_MODE=false` 是逃生门。
  - goal 模式下模型可能延长单个 Turn；仍受 `P4_MAX_TASK_SECONDS` 与
    `P4_MAX_AGENT_ITERATIONS` 约束，且提示词明确要求完成或如实报阻塞。
  - 输入法回车判定给 `compositionend` 后加了 120ms 宽限窗口，极快的连续两次回车可能被合并；
    代价远小于误发送。
- 回滚：
  - 只回滚 goal 模式：`P4_CODEX_GOAL_MODE=false` 后重启。
  - 全部回滚：还原应用改动并重启 API/Worker/Web；无 schema 与数据迁移。

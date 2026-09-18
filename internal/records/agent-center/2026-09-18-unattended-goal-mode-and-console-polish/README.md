# agent 中心 无人值守 goal 模式与对话渲染优化

- 日期：`2026-09-18`
- 结果：`PASS`（代码改动、单元/接口测试、构建、渲染复核，以及同日后续的本机部署与线上冒烟任务）
- 工作类型：`code_change`
- 问题来源：工程师对 agent 中心控制台的三条反馈（默认无人值守、Markdown 渲染与重复回复、输入法回车误发送）
- 源码版本：`device-test-agent @ eebbbbd` 工作区（含未提交改动；本次改动未单独提交，见「未覆盖项」）
- 环境：Apple Silicon macOS 工作站；host 模式 Codex CLI `0.154.0`；固定 Agent 镜像 CLI `0.147.0`；前端 React 19 + Vite 6 + Vitest 4

## 结论

三条反馈都在各自所属层改完，并有可复核证据：

1. **默认无人值守**：任务 Codex 的 Turn 默认带 `-c features.goals=true`（新配置项
   `P4_CODEX_GOAL_MODE=true`），任务提示词开头加入无人值守目标说明（用 `create_goal` 建立
   目标、不向工程师追问、遇歧义自行取合理假设并记录、仅在受保护动作待审批或真实阻塞时以
   `partial` 结束）。受保护动作的审批策略没有放宽。
2. **对话 Markdown 渲染**：新增零依赖 Markdown 解析与渲染（标题、列表、表格、引用、围栏
   代码、行内代码、强调、链接），不解释原始 HTML，链接只放行 `http/https/mailto/绝对路径/
   页内锚点`；同时删除了与对话内容重复的 `Codex 结果` 面板。
3. **输入法回车**：新增 `shouldSubmitOnEnter()`，输入法组词中的回车（`isComposing`、
   `keyCode === 229`、组词中、以及 `compositionend` 后的短暂宽限窗口）不再发送，必须再按一次
   非组词回车才发送。

验收层级：`build`（后端 pytest、ruff、前端 typecheck/build、Alembic 迁移）为 `PASS`；
`visual_or_physical`（对话渲染）为 `PASS`（离线渲染工程 + 浏览器实看）；
`flash`/`transport`/`device_response`/`data_behavior` 为 `NOT RUN`（本次不涉及硬件）。

## 关键证据

- 完整门禁：`./manage.sh test` 通过——后端 `123 passed`、ruff `All checks passed!`、前端
  `13 passed` + build、Alembic `upgrade/check/downgrade` 全部正常、凭据扫描无命中。
- 渲染：`evidence/console-preview-dom.html` 是由控制台真实组件渲染出的静态 DOM（含表格、
  围栏代码、行内代码、强调、安全链接；不安全链接 `[点我](javascript:alert(1))` 保持纯文本）。
  同时在 Chrome 中实看同一组件的渲染结果，排版符合预期。
- 输入法回车：`evidence/frontend-markdown-tests.txt` 中 `shouldSubmitOnEnter()` 的 5 个断言
  （组词中/229/正常回车/Shift+回车/普通字符）。
- goal 能力：`evidence/codex-goals-support.txt` 记录 host CLI `0.154.0` 与固定镜像 CLI
  `0.147.0` 均声明 `goals` 特性；`--strict-config` 下 `features.goals` 是已知键、未知键才
  报错；无头 `codex exec` 实测存在 `get_goal` 工具。
- 环境前置：`./manage.sh doctor` 新增 goal 特性校验，host 模式实测通过；用桩 CLI 验证缺失
  特性时会以退出码 69 失败并提示 `P4_CODEX_GOAL_MODE=false`。
- 部署复核：`./manage.sh restart` 后 api/worker/web/model-gateway/postgres/redis 全部健康，
  host-broker 运行中，`doctor` 通过；线上前端产物包含 Markdown 渲染标记且不再含 `Codex 结果`
  面板；Device Center 只读概览 200（5/5 在线、0 租用）。
- 线上冒烟：真实任务 `057c6e48-9fe6-4fc4-9e5b-aac6bfd2280c` 以 `succeeded` 结束；数据库里该
  任务的 `task_turns.input_message` 以无人值守前言开头；Codex 会话工具序列为
  `create_goal → exec_command ×2 → task_status → update_goal`，证明线上确实跑在 goal 模式。

## 文件

- `report.md`：完整报告（背景、根因、改动、执行命令、验证边界与回滚）
- `run.json`：机器可读的结构化记录
- `evidence/manage-test-summary.txt`：完整门禁输出摘要（已脱敏路径）
- `evidence/frontend-markdown-tests.txt`：Markdown 解析与输入法回车单测输出
- `evidence/codex-goals-support.txt`：Codex goal 能力与严格配置校验输出
- `evidence/runtime-config-check.txt`：改动后实际注入的 Codex 参数、提示词开头与 host CLI
  启动期接受性复核
- `evidence/deploy-and-smoke-2026-09-18/`：部署动作、部署后状态、前端产物与 Device Center
  只读检查，以及线上冒烟任务的提示词 / goal 工具序列 / 事件摘要
- `evidence/console-preview-dom.html`：对话渲染的静态 DOM 证据
- `code/console-preview/`：可重建的离线渲染工程（含真实组件副本与 SHA256）
- `patches/`：本次未附带 patch，原因见「未覆盖项」

## 未覆盖项

- **首次记录时未部署、未跑真实任务**：这两项在同日后续授权后完成，见
  `evidence/deploy-and-smoke-2026-09-18/`。冒烟任务验证了 goal 模式会建立并完成目标、任务能
  跑完并出报告，但没有覆盖「复杂任务是否会真的不再追问」这类长流程模型行为。
- **未附 patch**：改动位于一个已有大量未提交改动的 `device-test-agent` 工作区，无法把本次改动
  与用户既有改动干净分离；提交后应以 commit 与 `git show` 为准。
- **容器模式未实测**：本机运行的是 host 模式，容器模式只验证了固定 CLI 版本的配置兼容性
  （见 `evidence/codex-goals-support.txt`），没有真实启动容器 Codex 任务。
- **结构化输出仍会被 provider 拒绝并走降级**：线上冒烟任务再次触发
  `structured_output_unsupported` 自动重试路径（既有设计），本次未深究 provider 侧原因。
- **只读 MCP 工具曾被自动审查拒绝**：线上冒烟中 `task_status` 的 MCP 调用被
  `--approve-for-me` 自动审查拒绝，模型改用只读 shell 完成任务；属既有行为，另行评估。

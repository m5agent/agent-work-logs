# 本机 opencode 工作台：DeepSeek 默认模型 + OpenViking 记忆

- 日期：`2026-12-01`
- 结果：`PASS`（本机服务级验证；不涉及对外发布）
- 工作类型：`infra_baseline`
- 问题来源：用户直接请求（无公开 issue/PR）
- 源码版本：`opencode v2.4.3`（Homebrew tap `anomalyco/tap/opencode-v2`）；`OpenViking 0.5.3`（本地 uv tool）
- 环境：macOS 26.5.1 arm64；本地 OpenViking 服务 `127.0.0.1:1933`；两个 launchd 常驻任务

## 结论

在本机安装了 opencode v2.4.3，默认模型配置为与 DSH 相同的
`deepseek-official/deepseek-flash`（DeepSeek 官方 API，1M 上下文、text+image），
并把 OpenViking 记忆库同时接成**读**与**写**两条链路：

- 读：`openviking-memory` 插件在每次模型调用前检索相关记忆，以
  `<openviking-context>` 块注入系统提示；MCP 服务提供 24 个记忆工具供按需检索。
- 写：`ai.openviking.ingest.opencode` 常驻服务把 opencode 会话回放到 OpenViking，
  提交后异步抽取记忆。

验证覆盖到服务级行为：真实会话中模型引用了记忆条目原文；新会话在 25 秒内自动提交并抽取记忆；
8/8 个 opencode 会话全部入库并提交。

## 关键证据

- 召回注入：新会话中模型正确复述注入块第一条记忆的 uri 与内容；健康检查 `--deep` 判定 `YES`。
- 召回质量：提问历史审查结论时，模型返回该记忆的完整理由与来源 uri。
- 写入链路：`ingest status` 显示 8/8 会话、`needs_commit=0`，逐会话 `commit_count=1`。
- 记忆产出：由 opencode 会话抽取出的记忆文件已落库（内容为本次配置的确认，无密钥信息）。
- MCP：连接日志 `mcp connected server=openviking tools=24`。

## 文件

- `report.md`：完整报告（架构、实现、验证过程、边界、回滚）
- `run.json`：结构化记录
- `evidence/`：健康检查、ingest 状态、版本与安装文件清单
- `patches/`：两处 OpenViking 侧最小补丁（opencode v2 适配、watch 空闲提交修复）

## 未覆盖项

- opencode TUI 长时间交互使用与稳定性（NOT RUN）：仅用 `opencode run` 做了功能验证。
- opencode Desktop / Web 客户端（NOT RUN）：未安装、未验证。
- 跨目录的 peer 归属规则（PARTIAL）：只验证了默认 peer 解析路径，未逐一验证多仓库场景。
- OpenViking 升级后的补丁保持（NOT RUN）：升级会覆盖补丁，需运行 `reapply.sh` 并复跑 `check.sh`。

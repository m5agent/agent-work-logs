# m5agent 统一看板：Codex app-server 工作中状态识别

- 日期：`2026-10-19`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户现场反馈（正在工作的会话被显示为最近会话）
- 源码版本：`m5agent-dashboard @ 6546a850a747aa017bd51d01321a56a0999aaa75`
- 环境：Apple Silicon 工程工作站、Codex Desktop/TUI 真实运行中会话、已安装 LaunchAgent

## 结论

看板现在会根据 rollout 生命周期识别 Codex Desktop/TUI 的真实进行中 turn，不再只依赖
`codex exec` 进程。修复后，当前两个正在工作的会话进入 `Working Now`，并从 `Recently idle`
中移除；实时快照、浏览器页面和回归测试均通过。

## 关键证据

- 运行：`pytest tests -q` 为 `12 passed`。
- 实时快照：`active_agents=2`、`recent_agents=8`，活动与会话列表无重复。
- 状态迁移：其中一个 turn 完成后，活动数从 2 变为 1，该会话随即出现在 `Recently idle`。
- 浏览器：Chrome 中两个进行中会话显示在 Agents 页 `Working Now`，已结束会话位于
  `Recently idle`；截图见 `evidence/dashboard-agents-working.png`。
- 部署：重启 LaunchAgent 后，页面、静态资源和 `/api/snapshot` 均返回 HTTP 200。

## 文件

- `report.md`：根因、改动和验证边界
- `run.json`：结构化记录
- `evidence/`：测试输出、实时验证摘要、截图、commit 信息
- `patches/`：可应用于声明 base commit 的完整修复 patch

## 未覆盖项

- 未操作任何 M5Stack 硬件节点；本次只涉及本机常驻看板的数据判定和页面展示。
- 超过 30 分钟没有任何 rollout 写入的长 turn 会被视为非活动；可通过
  `DASHBOARD_ACTIVE_SESSION_GRACE` 调整。

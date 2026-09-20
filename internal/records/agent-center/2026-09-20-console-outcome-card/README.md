# agent 中心 控制台把结构化结论渲染成人话（不再显示 JSON）

- 日期：`2026-09-20`
- 结果：`PASS`（渲染改动 + 前端单测 + 真实任务数据渲染复核 + 已部署）
- 工作类型：`code_change`
- 问题来源：工程师反馈「聊天框输出一堆 JSON，不能直接说做没做完、没做完卡在哪吗」
- 源码版本：`device-test-agent` 工作区（未单独提交）
- 环境：Apple Silicon macOS 工作站；host 模式；React 19 + Vite 6 + Vitest 4

## 结论

聊天框里那一大段 JSON 是 **Agent 的最终结论对象**：任务契约要求模型最后返回 `status/summary/changes/tests/risks/next_actions`，
而控制台之前把它当普通消息原样渲染。现在聊天框改为渲染**人话卡片**：

- 顶部徽标：`已完成` / `未完成` / `失败` + 「任务结论」；
- 正文：一句人话总结（做没做完、卡在哪、需要工程师做什么）；
- 分节：改了什么 / 验证 / 风险·未覆盖 / 下一步；
- 原始 JSON 不再出现在对话区，只保留在折叠的「原始事件」里；
- 任务标题行新增目标状态徽标（例如 `已完成` + `目标未达成`），避免"状态说成功、目标其实没达成"的误读。

同时把提示词收紧：`summary` 必须是给工程师看的一句话（是否完成、卡在哪、下一步要工程师做什么），
不得包含 JSON 或字段名。

## 关键证据

- 真实数据渲染：`evidence/outcome-card-dom.html` 是用工程师那条任务的**真实结论对象**通过同一组件
  （`parseTaskOutcome` + `OutcomeCard`）渲染出的静态 DOM，首部即 `outcome-card outcome-partial` /「未完成」。
- 浏览器实看：同一渲染在 Chrome 中确认过版式（徽标、总结、分节列表都正常）。
- 前端单测：`frontend/src/outcome.test.ts`（4 个用例）+ 既有用例，前端共 `17 passed`。
- 门禁：`./manage.sh test` → 后端 `130 passed`、Ruff 全过、前端 `17 passed` + build、Alembic 正常、
  凭据扫描无命中；部署后线上产物含 `任务结论` / `目标未达成` / `outcome-card` 标记且不再含旧的重复面板。

## 文件

- `report.md`：完整报告
- `run.json`：机器可读记录
- `evidence/outcome-card-dom.html`、`evidence/manage-test-summary.txt`

## 未覆盖项

- **工程师那条任务本身仍未完成**：与本次渲染改动无关，阻塞点是 DUT 可能启用 flash encryption，
  未加密镜像无法启动（UART 0 字节、点阵全黑）；恢复固件已上传且恢复烧录审批已批准，等待执行。
- **未做真实浏览器登录态截图**：验证用的是同一组件 + 真实结论数据的离线渲染，避免在记录中引入
  浏览器标签等无关信息。
- **容器 `broker` 模式未实跑**：本次只涉及前端与控制台渲染。

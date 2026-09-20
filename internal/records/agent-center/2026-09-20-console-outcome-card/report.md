# agent 中心 结论渲染成人话：报告

## 背景

- 来源：工程师反馈任务对话区输出的是一大段 JSON，看不出「做没做完、卡在哪」
- 现象：Agent 的最终消息是任务契约要求的结论对象（`status/summary/changes/tests/risks/next_actions`），
  控制台把它当普通文本渲染，于是聊天框显示原始 JSON
- 目标：让对话区直接说人话，同时保留原始数据用于追溯

## 结论

- 状态：`PASS`
- 根因：前端 `buildConversation()` 只做 `agent_message.text` 原样渲染，没有识别结构化结论
- 改动范围：
  - 新增 `frontend/src/outcome.ts`（`parseTaskOutcome` / `outcomeStatusLabel`）与单测；
  - `frontend/src/App.tsx`：对话轮次增加 `outcome` 字段，渲染 `OutcomeCard`；标题行增加目标状态徽标
    （`目标已达成` / `目标未达成` / `执行失败`）；
  - `frontend/src/styles.css`：结论卡片样式；
  - `backend/app/worker.py`：提示词要求 `summary` 用人话写、且不得包含 JSON 或字段名。

## 证据

### 代码或配置

```text
parseTaskOutcome(text)
  ├─ 整条消息是结论对象          → 直接解析
  ├─ ```json {…}``` 包在正文里   → 解析并保留正文
  └─ 其他                        → 返回 null（照旧按 Markdown 渲染）
OutcomeCard(outcome) → 徽标 + 一句总结 + 改了什么 / 验证 / 风险 / 下一步
```

### 执行

- 用工程师任务 `85e5691d-…` 的真实结论对象渲染静态 DOM，产出
  `evidence/outcome-card-dom.html`（首部为 `outcome-card outcome-partial` /「未完成」），并在 Chrome 实看。
- 前端单测 `frontend/src/outcome.test.ts` 覆盖：整条 JSON、带正文的围栏 JSON、非结论 JSON、普通文本、
  状态标签映射。
- 门禁 `./manage.sh test`：后端 130 passed、Ruff 全过、前端 17 passed + build、Alembic 升级/检查/降级正常、
  凭据扫描无命中；部署后线上前端产物包含新渲染标记且不再包含旧的重复面板。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | `./manage.sh test` 全量门禁 |
| data_behavior | PASS | 真实结论对象经同一解析/渲染路径产出可读卡片 |
| visual_or_physical | PASS | 浏览器实看卡片版式（标题、总结、分节列表） |
| device_response | NOT RUN | 与本次渲染改动无关 |
| delivery | NOT RUN | 未创建 GitLab MR |
| review | PASS | 原始 JSON 仍完整保留在「原始事件」与任务结果中，未丢失可追溯性 |

## 验证边界

- 工程师任务本身的阻塞（疑似 flash encryption 导致未加密镜像无法启动）与本次改动无关，仍需硬件侧结论。
- 未在登录态下截图真实控制台页面；验证使用同一组件 + 真实数据的离线渲染。

## 风险与回滚

- 风险：解析只识别带 `status` 与 `summary` 的对象；其他 JSON 仍按原样/ Markdown 渲染，不会误吞正常内容。
- 回滚：还原前端改动并重启 Web；无 schema 与数据迁移。

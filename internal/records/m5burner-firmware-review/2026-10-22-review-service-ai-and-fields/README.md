# 审查服务：AI 审查、内容字段与中文结论

- 日期：`2026-10-22`
- 结果：`PASS`（AI dry-run 链路）
- 工作类型：`service_debug`
- 源码提交：`ec58346`

## 变更

网页点击审查不再固定走确定性规则：

- 待审列表的 `AI 内容审查（Codex）` 勾选项已启用，默认勾选；
- 每个任务独立启动 Codex 会话；
- 详情页显示标题、版本名、固件描述、版本描述、分类、设备、设备编码、源码地址、封面；
- 显示 AI 中文内容结论；
- 显示 effective 静态分析，允许空 OTA app1 槽；
- 最终结论改为简洁中文，不再把整段串口贴进 conclusion；
- 提交 Burner 仍是显式动作，`submit_enabled=false` 时只做 dry-run。

## 实测

MotoNav v7.12.3：

- Codex thread 已创建；
- input tokens：`28795`；
- output tokens：`76`；
- AI 结论：`导航固件与设备描述一致，内容合规。`
- 静态有效判定：`app0` 有效，`app1` 为空槽；
- 模拟器修复后：`SIM_VERIFIED`；
- Burner 提交：**NOT SENT**。

## 证据

- `evidence/dashboard.png`
- `evidence/summary.json`

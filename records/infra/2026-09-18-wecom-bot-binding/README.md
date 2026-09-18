# 基础设施 企业微信机器人 Skill 安装与绑定

- 日期：`2026-09-18`
- 结果：`PASS`（Skill 安装、CLI 安装、机器人授权绑定）；`PARTIAL`（业务域可用性仅抽样探测）
- 工作类型：`infra_baseline`
- 问题来源：用户要求安装企业微信 Skill 并绑定机器人
- 环境：macOS 工作站、Node.js 22、Codex CLI

## 结论

已从公开仓库安装 `wecom-unified` Skill 并完成企业微信机器人授权绑定。CLI 版本 `1.3.0`
满足 Skill 要求的下限 `1.2.1`，授权状态为 `authorized`。

抽样探测显示该企业仅开通了部分业务域接口：待办域可用，会话、通讯录、文档、邮件、会议和微盘
域在当前企业侧返回权限或接口未开通错误。绑定本身完整，能力边界取决于企业管理员开通的接口。

## 关键证据

- 安装来源与版本：见 `run.json`
- 授权状态：`authorized`
- 业务域探测矩阵：`evidence/domain-probe.md`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/domain-probe.md`：业务域可用性探测结果

## 未覆盖项

未逐个调用全部业务域接口，只抽样探测了六个常用域。未执行任何写操作或消息发送。

# agent-work-logs

`m5agent` 的工作记录仓库：Issue 处理、PR/MR 评审、代码改动、硬件验证、服务排障和工程报告的
可复查归档。

这里保存的是**证据和过程**，不只保存最终结论。每条记录应能让未参与的人回答四个问题：
做了什么、在什么环境做的、观察到什么、还有什么没有验证。

对外回复 Issue、PR/MR 或同事时，引用本仓库中对应记录的固定 commit 链接可以给出更完整的细节，
而不必把这些内容塞进评论正文。

## 双仓库

| 仓库 | 可见性 | 用途 |
| --- | --- | --- |
| 内部 GitLab `dev.bot/agent-work-logs` | internal | 内部同事查看；内容与公开仓库一致 |
| GitHub `m5agent/agent-work-logs` | public | 公共 Issue/PR 引用 |

两个仓库保持**相同内容**。因此本仓库中所有内容都必须默认可公开，内部端点、凭据和唯一设备标识
一律不写入，具体边界见 [脱敏规则](docs/redaction-policy.md)。

## 记录索引

| 日期 | 对象 | 主题 | 结果 | 记录 |
| --- | --- | --- | --- | --- |
| 2026-09-18 | 基础设施 | 企业微信桥接服务访问控制调整与沙箱修复 | PASS（白名单移除、沙箱可写实测通过） | [查看](records/infra/2026-09-18-wecom-bridge-access-control/) |
| 2026-09-18 | 基础设施 | 企业微信智能机器人长连接接入 | PASS（长连接认证与收消息）；PARTIAL（端到端回复待复测） | [查看](records/infra/2026-09-18-wecom-aibot-long-connection/) |
| 2026-09-18 | 基础设施 | 企业微信机器人 Skill 安装与绑定 | PARTIAL（安装/绑定/出站 PASS；入站 NOT RUN） | [查看](records/infra/2026-09-18-wecom-bot-binding/) |
| 2026-09-17 | 基础设施 | M5Stack 仓库版图与 GitLab 权限基线 | PASS（可见性与权限实测）；PARTIAL（写权限仅抽样验证） | [查看](records/infra/2026-09-17-repo-landscape-and-permissions/) |

## 目录结构

```text
agent-work-logs/
|-- records/
|   `-- <target-slug>/
|       |-- README.md
|       `-- <YYYY-MM-DD>-<topic>/
|           |-- README.md
|           |-- report.md
|           |-- run.json
|           |-- evidence/
|           |-- patches/
|           `-- code/
|-- docs/
|   |-- work-record-workflow.md
|   |-- record-format.md
|   `-- redaction-policy.md
`-- templates/
    `-- work-record/
        |-- README.md
        |-- report.md
        `-- run.json
```

目录名使用小写 ASCII 和连字符。同一对象的多轮工作放在同一对象目录下，每次使用独立的日期和主题目录。

## 结果等级

- `PASS`: 目标行为在声明的验收层级通过，并有原始证据。
- `PARTIAL`: 部分核心步骤通过，但仍缺少会影响最终结论的验证。
- `FAIL`: 已执行，目标行为未通过。
- `NOT RUN`: 因环境、硬件、权限或依赖条件不足而没有执行。
- `REVIEW`: 只完成阅读、评审或分析，没有可执行验证。

一条记录可以同时包含多个层级结果。不要用单一总状态掩盖未覆盖项。

## 工作类型

Issue 处理、PR/MR 评审、代码改动、硬件验证、服务排障、环境基线和纯报告都可以作为一条记录，
用 `run.json` 的 `kind` 字段区分。

## 新增记录

1. 先阅读 [工作流](docs/work-record-workflow.md)、[记录格式](docs/record-format.md) 和
   [脱敏规则](docs/redaction-policy.md)。
2. 复制 `templates/work-record/` 到 `records/<target-slug>/<YYYY-MM-DD>-<topic>/`。
3. 补齐 `README.md`、`report.md`、`run.json` 和 `evidence/`。
4. 更新对象级 README 和本文件的记录索引。
5. 按工作流完成验证、提交、推送和远端回读。

## 安全约束

- 不提交 token、API key、Wi-Fi 密码、私钥、Cookie 或客户数据。
- 不提交内网 URL、内网 IP、服务器路径、测试槽 ID、MAC、序列号、RFID EPC/UID 等唯一标识。
- 默认不提交固件二进制、ELF 或 map 文件；记录 artifact ID、SHA256、大小和可重建工程即可。
- 涉及擦除、烧录、写标签、量产或 OTA 等不可逆操作时，报告必须写明风险和授权范围。
- 原始日志可以裁剪无关噪声，但不能改写会影响结论的字节、错误码或时间顺序。

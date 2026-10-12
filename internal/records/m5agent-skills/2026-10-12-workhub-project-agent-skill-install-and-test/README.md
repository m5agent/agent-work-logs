# m5agent WorkHub 项目数据 skill 安装与端到端连通测试

- 日期：`2026-10-12`
- 结果：`PASS`（安装 + 四层客户端测试全通过）；`NOT RUN`（原生 MCP 路径、Codex 自动加载）
- 工作类型：`infra_baseline` + `report`
- 问题来源：用户要求——从内网 Skill Hub 下载日报系统的 skill 并测试是否正常
- 源码版本：内网 Skill Hub 上的 `workhub-project-agent`（`updatedAt 2026-10-12T08:43:03Z`，4 文件 / 13463 字节）
- 环境：Apple Silicon macOS 工作站；Codex CLI；Python 标准库客户端；内网 Skill Hub 与 WorkHub MCP 服务（端点未公开）

## 结论

从内网 Skill Hub 下载并安装了日报/项目数据 skill `workhub-project-agent`，安装副本与 Hub 包**逐字节一致**。
按 skill 自带的验收路径做了四层实测，全部通过：服务连通与数据新鲜度（`status`）、确定性 SQL 查询路径、
单条记录取证（`read`）、以及开放式语义检索（`rag`）。**该 skill 可以正常使用。**

需要说明的是：本次全部通过 skill 自带的零配置客户端（`scripts/workhub_mcp_client.py`）执行，因为本会话
工具集中并不存在原生工具 `mcp__workhub_project__query_project_agent`——这与 SKILL.md 规定的回退路径一致。

## 关键证据

- Hub 目录：共 19 个技能；目标技能 `workhub-project-agent`，4 文件 / 13463 字节 / `2026-10-12T08:43:03Z` 更新。
- 下载与安装：zip 下载 HTTP `200`、6638 字节、单一顶层目录；解包后与安装副本 `diff -r` 无差异。
- `status`：`status=ok`、`read_only=true`、`backend=internal_rag`；计数 `daily=16023`、`tasks=14834`、`projects=540`、`orders=1120`、`archives=2`；`daily` 最新快照与 `projects` 最新同步均为当日。
- SQL 路径：两次确定性查询均被正确路由为 `query_path=sql`；无匹配时返回“已验证无匹配”（`returned=0`），而非扩散到语义检索；有匹配时返回 3 条 task 记录。
- `read` 取证：按资源 ID 读取返回 1 条 `kind=task` 记录（正文长度 65 字符，内容已脱敏）。
- RAG 路径：开放式问题被路由为 `query_path=rag`，返回 3 条记录，`truncation=null`、`relevance.none_probability=0.03`、`judgement=ok`，耗时约 4.4s。
- 只读性：服务自报 `read_only=true`，全程无写操作；未向任何外部系统发布内容。

## 文件

- `report.md`：完整报告（目标、执行、四层验证结果、边界与风险）
- `run.json`：机器可读记录
- `evidence/hub-catalog-and-download-summary.txt`：Hub 目录与下载校验摘要（脱敏）
- `evidence/client-status-summary.txt`：`status` 输出摘要（脱敏）
- `evidence/client-query-tests-summary.txt`：SQL / read / RAG 三类查询测试摘要（脱敏）

## 未覆盖项

- **原生 MCP 路径未测**：未向 `config.toml` 添加 WorkHub MCP 条目，因此未验证原生工具形态；本次只覆盖 skill 自述的默认零配置路径。
- **Codex 自动加载未验证**：skill 已落到全局 skill 目录，但新增技能需重启 Codex App 才会被会话自动加载，本次会话内无法验证该步。
- **无写入验证**：服务按设计只读，本次没有也无法测试任何数据变更能力。
- **业务结论未验证**：本次测的是通路与协议，未对任何具体项目/任务的业务事实下结论。

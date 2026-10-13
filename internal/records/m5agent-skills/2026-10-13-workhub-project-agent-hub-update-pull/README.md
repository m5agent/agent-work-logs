# workhub-project-agent：拉取 Skill Hub 上游更新并验证分页能力

- 日期：`2026-10-13`
- 结果：`PASS`（拉取、安装、字节一致校验、分页取全验证全部通过）
- 工作类型：`infra_baseline` + `report`
- 问题来源：用户要求「去 skill hub 更新一下」（含义为：用 Hub 上的新版本更新本机技能）
- 源码版本：内网 Skill Hub `workhub-project-agent`，`updateCount=7` / `updatedAt 2026-10-13T05:32:55Z`（本机时区 13:32）
- 环境：Apple Silicon 工作站；skill 自带只读客户端；内网 Skill Hub（端点未公开）

## 结论

Hub 上出现了**由他方发布的新版本**（`updateCount 6 → 7`），与上午 m5agent 自己发布的版本（`updateCount=6`，01:54Z）不是同一次更新。
新版是**上游重写**：客户端新增 `--query-plan`、`--cursor`/`--snapshot-id` 分页参数，`--limit` 语义改为"页大小"，`read` 取消 8 条上限；
`SKILL.md` 删除 m5agent 上午新增的三个小节，改为**基于游标的分页取全量流程**，并新增"某日工作情况""最近 7 天项目进度"的取数规则。

已拉取安装到本机并与 Hub 包**逐字节一致**。**关键验证：服务端确实支持游标分页** —— 用昨日（2026-10-12）日报实测，
6 页取满 **117 条**，末页 `has_more=false`、`complete=true`，与响应 `total=117` 一致；共覆盖 **53 位**同事、**65 个**项目。

## 关键证据

- 版本演进：`updateCount 5`（原始）→ `6`（m5agent 上午发布，`2026-10-13T01:54:15Z`）→ `7`（他方发布，`2026-10-13T05:32:55Z`，`size 18307 → 20077`）。
- 变更范围：4 个文件全变；客户端 `+36/-4` 行、`SKILL.md +68/-82` 行、`references/mcp-setup.md +31/-17` 行、`agents/openai.yaml +1/-1` 行。
- 安装校验：`diff -r` Hub 包与本机技能目录**无差异**；`scripts/workhub_mcp_client.py` SHA256 `bde992b8…`。
- 分页实测：第 1 页 `returned=20 / has_more=true / total=117`；逐页携带同一 `snapshot_id` 与 `next_cursor`；
  第 6 页 `returned=17`，累计 117，`has_more=false`、`complete=true`。
- 覆盖规模（昨日日报）：去重 53 位同事、65 个项目。

## 文件

- `report.md`：完整报告（版本对照、变更审阅、验证、边界、回滚）
- `run.json`：机器可读记录
- `evidence/hub-version-and-diff.txt`：Hub 版本元数据与逐文件差异摘要（脱敏）
- `evidence/pagination-verification.txt`：分页取全的实测过程与统计（脱敏）

## 未覆盖项

- **未重启验证加载**：技能内容更新需重启 Codex App 才会重新注入，本次未重启；当前会话内仍为旧内容。
- **未审阅上游改动意图**：只做了行为与安全审阅（无凭据外泄、无破坏性操作），未与发布者确认设计意图。
- **未验证所有分页边界**：只验证了单日日报（6 页）；未验证跨日大范围、快照过期、游标失效等边界。
- **上午 m5agent 的文档改动已被上游覆盖**：其"参数限制/计数优先/新鲜度"三节在新版中不存在，新版以分页流程替代；如需保留需另行与上游协调。
- **未改服务端**：分页能力由服务端提供，本次仅确认其可用，未改服务端实现。

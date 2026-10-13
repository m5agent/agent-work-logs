# workhub-project-agent（日报系统 skill）内容更新与重新发布

- 日期：`2026-10-13`
- 结果：`PASS`（更新、实测验证、发布回内网 Skill Hub、回读比对全部通过）
- 工作类型：`report` + `infra_baseline`
- 问题来源：用户要求「更新一下日报 skill」
- 源码版本：内网 Skill Hub `workhub-project-agent`，发布前 `updateCount=5` / `updatedAt 2026-10-12T08:43:03Z`
- 环境：Apple Silicon 工作站；skill 自带只读客户端；内网 Skill Hub（端点未公开）

## 结论

发布前 Hub 版本与本机安装副本**逐字节一致**，说明 Hub 上没有待同步的新版本，因此本次更新含义是**改进 skill 内容本身**。
更新聚焦于 2026-10-12 首次实战中真实踩到、且原文档未覆盖的四类问题：客户端参数硬限制、汇总类问题的"计数优先"取数法、
措辞决定 SQL/RAG 路由、数据新鲜度必须随答案披露。

变更**纯增量**（未删除任何原有条款），只改 3 个文件；已发布回 Hub（HTTP 201，`updateCount 5 → 6`），
回读包与本机副本**逐字节一致**。

## 关键证据

- 参数限制逐条实测（均按文档描述触发 usage 错误、退出码 2）：`--max-chars 900`、`--limit 21`、`read` 缺 `--resource`、
  `search` 传 `--resource`、`read` 传 9 个资源。
- 计数优先取数法实测：`2026-10-13 日报 条数统计` → `query_path=sql`、`complete=true`、`count=4`；明细查询 `returned=4` → 两者一致，判定未截断。
- 路由措辞差异实测：`所有项目 状态 统计` → `sql`（`complete=true`/`bounded=false`）；`项目进度统计` → `rag`（`complete=false`/`bounded=true`），**两者都带 summary 计数记录**。
- 发布：`POST /api/skills/upload`（multipart，单一顶层目录）→ HTTP `201`；`updateCount 5 → 6`、`updatedAt → 2026-10-13T01:54:15Z`、`size 13463 → 18307`。
- 回读：重新下载解包后与 `~/.codex/skills/workhub-project-agent` `diff -r` 无差异；`SKILL.md` SHA256 前后一致。

## 文件

- `report.md`：完整报告（动机、改动清单、验证、边界、回滚）
- `run.json`：机器可读记录
- `evidence/change-summary.txt`：三个文件的改动摘要（脱敏）
- `evidence/verification-runs.txt`：实测命令与观察结果（脱敏）

## 未覆盖项

- **未在本机重启验证自动加载**：skill 内容更新不影响加载机制，但按既有结论仍需重启 Codex App 才会重新注入；
  本次未重启，未复验。
- **未验证其他同事环境**：Hub 是共享分发点，但本次只在本机验证了客户端行为一致性。
- **未做版本号管理**：Hub 该 skill 的 `version` 字段为空，更新靠 `updateCount`/`updatedAt` 区分，无语义化版本。
- **未修订服务端**：本次只改 skill 文档与默认提示词，未改 WorkHub 服务、客户端脚本逻辑或查询路由实现。

# workhub-project-agent 内容更新与重新发布报告

## 背景

- 来源：用户要求「更新一下日报 skill」（日报系统 skill 即 Skill Hub 上的 `workhub-project-agent`）。
- 先决判断：发布前先比对了 Hub 版本与本机安装副本 —— `updatedAt` 仍为 2026-10-12、文件数/大小一致、
  逐字节 `diff -r` 无差异，**Hub 上没有待拉取的新版本**。因此本次「更新」按"改进 skill 内容"执行。
- 目标：把 2026-10-12 首次实战中真实踩到、而原文档未覆盖的坑写进 skill，使其可直接复用；验证后发布回 Hub。

## 结论

- 状态：`PASS`
- 根因或关键判断：原 skill 的问题**不在查询能力，而在使用引导缺失**。三处缺口：
  1. 客户端参数硬限制（如 `--max-chars` 下限 1000）完全未文档化，调用方只能靠报错试出来；
  2. "统计/汇总类"问题缺少可取数的固定套路（先取权威计数、再比明细），导致容易把有界返回当全量；
  3. 没有说明**措辞会决定 SQL / RAG 路由**，而同一意图换个说法就落到不同路径、信封可信度也不同。
- 改动范围：3 个文件、纯增量，未删除任何原有条款，未改客户端脚本逻辑，未改服务端。

## 改动清单

| 文件 | 改动 | 依据 |
| --- | --- | --- |
| `SKILL.md` | 新增 `## Bundled client constraints`（参数区间表 + `missing` 字段说明）；新增 `## Aggregate and "digest" questions`（计数优先两步法、路由措辞对照表、`status_labels` 用法）；新增 `## Freshness`（必须披露快照时间）；示例补 macOS/Linux 调用形式 | 4 类问题均有 2026-10-12/13 的实测记录 |
| `agents/openai.yaml` | `default_prompt` 增加"凡涉及总数先跑计数查询" | 与新增的计数优先流程对齐 |
| `references/mcp-setup.md` | 补 macOS/Linux 调用块；补客户端参数区间说明 | 原文只有 PowerShell 示例 |

保留不变：`SKILL.md` 的 front matter（`name` / `description`）逐字节未改，避免影响技能触发条件；`scripts/workhub_mcp_client.py` 未改。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | 打包为单一顶层目录 zip（9090 字节，8 条目），`SKILL.md` 位于目录根部，符合 Hub 上传规范 |
| transport | `PASS` | `POST /api/skills/upload`（multipart `archive`）返回 HTTP `201`；重新 `GET .../download` 返回 HTTP `200` |
| device_response | `PASS` | 目录元数据变更：`updateCount 5 → 6`、`updatedAt → 2026-10-13T01:54:15Z`、`size 13463 → 18307` |
| data_behavior | `PASS` | 回读解包后与 `~/.codex/skills/workhub-project-agent` `diff -r` 无差异；`SKILL.md` SHA256 `4d22b5cb…` 两侧一致 |
| visual_or_physical | `NOT RUN` | 本任务不涉及硬件 |
| review | `PASS` | 通读原 `SKILL.md`、`references/mcp-setup.md`、Hub `llms.txt` 上传规范后再改；发布使用文档规定的接口而非猜测 |
| delivery | `PASS` | Hub 已更新；工作记录已提交并推送内部 GitLab |

### 文档化内容的实测依据

新增条款全部经实跑验证，而非从代码推断：

1. **参数限制**：`--max-chars 900` → `--max-chars must be between 1000 and 200000`（exit 2）；
   `--limit 21` → `--limit must be between 1 and 20`；`read` 缺 `--resource` / `search` 带 `--resource` /
   `read` 传 9 个资源 均按预期报错。
2. **计数优先两步法**：`2026-10-13 日报 条数统计` → `query_path=sql`、`complete=true`、`bounded=false`，`summary count=4`；
   随后 `2026-10-13 日报` → `returned=4`、`bounded=true`。计数与明细相等 → 明细未截断。
3. **措辞决定路由**：`所有项目 状态 统计` → `sql`（`complete=true`/`bounded=false`）；
   `项目进度统计` → `rag`（`complete=false`/`bounded=true`）。
4. **计数记录在两条路径都会出现**：上述两个项目查询**都**返回了 `summary:count:project`，且 count 相同（540）。
   因此文档明确写的是"SQL 信封才能证明计数是全范围扫描"，而不是"RAG 没有计数记录"。
5. **订单类计数到不了 SQL 路径**：`订单总数统计`、`订单 条数统计`、`统计 所有订单 数量` 三种措辞全部落在 `rag`
   （`complete=false`），但都带 `summary:count:order`（1120）。文档据此给出"按路由如实标注"的处理方式。

> 修订记录：起草时曾写入两条**错误断言**（"`项目进度统计` 无 summary 记录"、"`订单总数统计` 是 SQL 计数示例"），
> 实测后均已改正。此处保留该过程，说明文档结论来自验证而非抄写。

## 验证边界

1. **未重启验证加载**：内容更新不影响加载机制；按既有结论，新增/更新技能需重启 Codex App 才重新注入，本次未重启。
2. **仅本机验证**：Hub 为共享分发点，未在其他同事环境复验客户端行为。
3. **无语义化版本**：Hub 的 `version` 字段为空，只能靠 `updateCount` / `updatedAt` 识别版本。
4. **路由行为为观察结论**：SQL/RAG 路由由服务端决定，本记录只描述实测到的措辞差异，未声称其内部判定规则。
5. **`status_labels` 为观测样例**：文档给出的是实测到的映射，并明确要求以响应返回值为准。

## 风险与回滚

- 不可逆操作：无。Hub 上传为同 id 覆盖更新，且服务端保留备份（`llms.txt` 明示 "keeps a server backup"）。
- 影响面：所有从 Hub 拉取该 skill 的同事；变更纯文档增量，不改变客户端脚本行为与查询能力。
- 回滚：发布前的包已本地留存，且旧版 `SKILL.md`（4595 字节，SHA256 `cfd312bb…`）可按同样规范重新打包上传覆盖；
  Hub 服务端亦保留上一版本备份。
- 数据边界：本记录不含内网端点/IP/端口，不含同事姓名与业务明细；skill 包本身的默认端点由其功能需要保留在包内，不写入本记录。

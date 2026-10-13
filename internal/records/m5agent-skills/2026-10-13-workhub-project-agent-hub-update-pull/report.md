# workhub-project-agent 上游更新拉取与分页能力验证报告

## 背景

- 来源：用户要求「去 skill hub 更新一下」。经澄清，指的是**用 Skill Hub 上的新版本更新本机技能**，而不是修改技能内容。
- 前置状态：当天上午 m5agent 曾对该技能做过内容改进并发布（`updateCount 5 → 6`）。
- 现象：本次检查发现 Hub 已再次更新（`updateCount=7`，`2026-10-13T05:32:55Z`），**4 个文件全部与本地不同**。
- 目标：拉取新版本 → 审阅变更 → 安装 → 校验字节一致 → 验证新能力真实可用。

## 结论

- 状态：`PASS`
- 根因或关键判断：Hub 上的 `updateCount 6 → 7` 是**他方发布的另一次更新**，而非上午那次发布的回读。
  新版是**上游重写**，核心变化有两处：
  1. **客户端新增游标分页**：`--cursor` + `--snapshot-id`，并把 `--limit` 语义从"业务结果上限"改为"页大小"（默认 8 → 20）；
     同时新增 `--query-plan`（结构化过滤描述，非 SQL），`read` 取消 8 条资源上限。
  2. **`SKILL.md` 改为分页取全量流程**：要求带同一 `snapshot_id` 与 `cursor=next_cursor` 反复取页，直到 `has_more=false`、`complete=true`；
     并新增"某日工作情况"（取该日全部日报行）与"最近项目进度"（最近 7 个自然日）两条取数规则。
- 关键验证：**服务端已支持该分页协议**——用昨日日报实测 6 页取满 117 条，末页 `complete=true` 且与服务端 `total` 一致。
  该更新不仅文档可用，且解决了我方上午遇到的"单日 117 条无法枚举"的实际限制。
- 改动范围：仅替换本机技能目录内容（4 个文件）；未改服务端、未改 `config.toml`，未执行任何写业务数据操作。

## 证据

### 版本对照

| 项 | 上午（本机此前） | 本次拉取后 |
| --- | --- | --- |
| updateCount | 6 | 7 |
| updatedAt | `2026-10-13T01:54:15Z`（本机发布） | `2026-10-13T05:32:55Z`（他方发布） |
| 包大小 | 18307 | 20077 |
| `SKILL.md` | 8869 B（含"参数限制/计数优先/新鲜度"三节） | 7806 B（改为分页取全量流程） |
| `scripts/workhub_mcp_client.py` | 6371 B | 7988 B |

### 变更审阅

- 客户端新增 `--query-plan`：仅做 JSON 对象校验后透传，属"结构化过滤描述"，脚本注释明确"never arbitrary SQL"；
  未引入凭据读取、执行外部命令或写入行为。
- 客户端新增 `--cursor` / `--snapshot-id`：仅透传服务端返回值，且强制两者成对出现。
- 未发现凭据硬编码、越权调用或破坏性操作；脚本仍为只读查询客户端。

### 安装校验

```text
diff -r <Hub 解包目录> ~/.codex/skills/workhub-project-agent   → 无差异
scripts/workhub_mcp_client.py SHA256 = bde992b8a1e8075a7fb8708a7376e13c10262a094123964be35ad97524c6707c
```

### 分页能力实测（昨日 2026-10-12 日报）

```text
page 1: returned=20  cumulative= 20  has_more=True   complete=False
page 2: returned=20  cumulative= 40  has_more=True   complete=False
page 3: returned=20  cumulative= 60  has_more=True   complete=False
page 4: returned=20  cumulative= 80  has_more=True   complete=False
page 5: returned=20  cumulative=100  has_more=True   complete=False
page 6: returned=17  cumulative=117  has_more=False  complete=True
```

- 累计记录数 `117` == 服务端 `total` `117` == 独立计数查询所得 `117`，三方一致。
- 覆盖规模：去重 **53 位**同事、**65 个**项目。
- 续页参数使用同一 `snapshot_id` 与上一页返回的 `next_cursor`，符合新版 `SKILL.md` 规定的取页方式。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | Hub 包单一顶层目录结构完整；4 文件均落盘；本地目录与 Hub 包 `diff -r` 无差异 |
| transport | `PASS` | 新版客户端可正常完成 MCP 握手并调用；`--cursor`/`--snapshot-id` 参数被服务端接受并返回下一页 |
| device_response | `PASS` | 服务端返回 `total`/`returned`/`has_more`/`next_cursor`/`snapshot_id`/`complete` 分页字段；末页 `complete=true` |
| data_behavior | `PASS` | 6 页累计 117 条 == `total` == 独立计数查询 117，证明分页无重复无遗漏 |
| visual_or_physical | `NOT RUN` | 本任务不涉及硬件 |
| review | `PASS` | 已逐文件 diff 审阅，确认客户端改动为只读查询扩展，无凭据或破坏性行为 |
| delivery | `PASS` | 新版本已安装至本机技能目录；工作记录已提交并推送内部 GitLab |

## 验证边界

1. **未重启验证加载**：技能更新需重启 Codex App 才重新注入，本次未重启，当前会话内仍是旧内容。
2. **未审阅发布者意图**：仅做行为与安全审阅，未与上游确认设计取舍。
3. **分页边界未穷尽**：只验证单日日报（6 页）。未验证跨日大范围、快照过期、游标失效、并发写入下的一致性等边界。
4. **上午本机文档改动被上游覆盖**：新版不含"参数限制 / 计数优先 / 新鲜度"三节；其计数与完整性思路已被分页流程与
   `complete=true` 判定替代。若需保留，需与上游协调而非本地覆盖。
5. **服务端未改**：分页由服务端提供，本次仅确认可用。

补测条件：需要长期依赖时，另行验证跨日大范围分页与游标过期行为。

## 风险与回滚

- 不可逆操作：无。仅覆盖本机技能目录；未改配置与服务端；未写业务数据。
- 影响面：本机该技能的行为与文档；`--limit` 默认值由 8 改为 20，调用方若不显式传参会一次取到更多行（属预期变化）。
- 回滚：两处本地备份可用 ——
  1. `~/Documents/skill-hub-backups/2026-10-13-workhub-project-agent-local-before-hub-pull.zip`（拉取前本机副本，含上午改动）；
  2. `~/Documents/skill-hub-backups/2026-10-13-workhub-project-agent-pre-update.zip`（更早的 Hub 版本）。
  如需回退 Hub 侧，可按上传规范重新打包上传；Hub 亦保留服务端备份。
- 数据边界：本记录不含内网端点/IP/端口与同事姓名；仅含统计口径所需的数量级数据。

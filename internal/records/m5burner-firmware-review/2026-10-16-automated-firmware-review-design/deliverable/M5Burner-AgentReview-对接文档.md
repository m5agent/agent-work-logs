# M5Burner「Agent 固件审查」接口对接文档

| 项 | 内容 |
| --- | --- |
| 文档版本 | v1.0 |
| 日期 | 2026-10-16 |
| 提交方 | 设备自动化测试 / Agent 审查侧（m5agent） |
| 接收方 | M5Burner 固件服务端研发 |
| 文档性质 | **接口对接与变更请求**（非缺陷报告） |
| 依据 | 2026-10-16 对现网 Agent Review 接口的**只读实测** + `/v3/api-docs` |
| 状态 | Agent 侧设计已完成；**实机审查流程尚未打通**（原因见 §3、§4） |

> 说明：本文所有「实测」结论均来自当日对现网接口的只读调用，可复现；
> 所有「未确认」项均已显式标注。本文不含任何凭据。

---

## 0. 本次材料清单

| 文件 | 用途 | 建议 |
| --- | --- | --- |
| `M5Burner-AgentReview-对接文档.md` | 人读主文档（背景、实测、需求、联调） | **发给对方主件** |
| `agent-review-api-changes.openapi.yaml` | OpenAPI 3.1 变更片段（paths + components） | **给对方的编码 Agent 直接吃**，可 diff/合并进现有 `/v3/api-docs` |
| `M5Burner-AgentReview-对接文档.html` / `.pdf` | 排版渲染副本 | 可选，仅用于留档或打印 |

> 若对方由 Agent 驱动开发，**优先交付 `.md` + `.yaml`**；PDF 只作留档，不建议作为对接主件。

---

## 1. 背景与目标

M5Burner 已开放 `agent-review` 接口，允许 Agent 对待审固件版本与资料修订给出审核结论。
我方（设备自动化测试侧）需要基于该接口构建**自动化固件审查**能力：

1. **内容合规审查**：固件详情、版本描述等不得含暴力、色情、违法等违规内容；
2. **静态固件检查**：BIN 格式、目标芯片、版本、一致性；
3. **实机运行验证（强制）**：必须能在真实设备上烧录并运行通过，才可放行。

目标是**尽量把可自动化的部分做完并回写状态，降低人工审核量**，同时保证结论可追溯、可复核。

---

## 2. 涉及的三方

| 角色 | 说明 |
| --- | --- |
| **Burner 服务端** | 本文对接对象。提供待审列表与审核结果提交 |
| **设备测试中心** | 我方内部硬件测试平台，提供烧录、串口、屏幕抓拍、测量能力 |
| **审查 Agent** | 我方。负责内容审查、静态检查、驱动实机验证、提交结论 |

调用链：`审查 Agent → 本地 Broker（持凭据） → Burner 服务端`，Agent 不直连 Burner。

---

## 3. 现状核对（实测结论）

### 3.1 已可用的能力

| 能力 | 接口 | 实测 |
| --- | --- | --- |
| 待审固件版本列表 | `GET /api/v1/integrations/firmwares/agent-review/firmware-reviews/pending` | ✅ 返回 2 条 |
| 待审资料修订列表 | `GET /api/v1/integrations/firmwares/agent-review/firmware-project-revisions/pending` | ✅ 返回 3 条 |
| 提交版本审核结果 | `POST /api/v1/integrations/firmwares/agent-review/firmware-reviews` | ✅ |
| 提交资料修订结果 | `POST /api/v1/integrations/firmwares/agent-review/firmware-project-revisions` | ✅ |
| OpenAPI 文档 | `GET /v3/api-docs`（97 path） | ✅ 可匿名读取 |

鉴权头 `X-WebBurner-Agent-Token` 实测有效；**缺失或错误返回 `401 {"code":401,"msg":"Agent接口令牌不正确"}`**。
Agent token 的权限范围实测为**上述 4 个接口**；`/api/v1/admin/*` 需要另一套 JWT `bearerAuth`，Agent token 会被拒（`401 请先登录`）。

### 3.2 待审固件版本返回字段（实测）

```jsonc
{
  "firmwareId": "…", "versionId": "…",
  "firmwareName": "…", "versionName": "…",
  "firmwareDescription": "{\"format\":\"markdown\",\"content\":\"…\"}",
  "versionDescription":  "{\"format\":\"markdown\",\"content\":\"…\"}",
  "sourceUrl": null,
  "categories": [{ "categoryId": "…", "categoryName": "…" }],
  "deviceNames": ["Chain DualKey"],
  "status": "PENDING",
  "visibility": "PUBLIC",
  "allowedActions": ["VIEW", "APPROVE", "REJECT"],
  "agentReviewResult": null,
  "binFile": {
    "fileName": "…bin",
    "fileSize": 8384512,
    "sha256": "1d79fd19…323437",
    "downloadUrl": "https://<cdn>/…/bin/<id>.bin"
  }
}
```

**注意**：`firmwareDescription` / `versionDescription` 是「Markdown 包装 JSON 的**字符串**」，
调用方必须二次 `json.loads` 后取 `content` 才能得到正文。

### 3.3 提交接口

```jsonc
POST /api/v1/integrations/firmwares/agent-review/firmware-reviews
{ "versionId": "…", "passed": true, "conclusion": "≤200 字符" }
```

回执（`FirmwareReviewResultVO`）：
`versionId / beforeStatus / afterStatus / reason / currentVersionUpdated / emailQueued / agentReviewResult`。

资料修订回执（`FirmwareProjectRevisionReviewResultVO`）：
`revisionId / firmwareId / beforeStatus / afterStatus / reason / agentReviewResult`。

---

## 4. 实测发现的问题（按影响排序）

### 🔴 F1　固件下载接口对 Agent 不可用

`GET /api/v1/firmwares/{firmwareId}/versions/{versionId}/download`

实测仅携带 Agent token 时返回 **`401 {"code":401,"msg":"请先登录"}`**，该接口需要 Web 端 JWT。
Agent 实际只能改用待审对象的 `binFile.downloadUrl`（CDN 直链，实测匿名 `200`）。

→ 接口名容易误导，需要明确「Agent 走 `downloadUrl`」或为 Agent 开放下载通道。

### 🔴 F2　缺少「审查阶段」概念，二值结论无法表达真实状态

当前只有 `passed: true/false`。以下三种情况会被压成同一个 `false`：

| 实际情况 | 合理处理 | 现状 |
| --- | --- | --- |
| 内容违规 | 拒绝 | `passed=false` |
| 内容正常，但实验室**无对应设备**，实机未跑 | **不应拒绝**，只是未审完 | `passed=false`（语义丢失） |
| 实机已跑但失败 | 拒绝 | `passed=false` |

→ Agent 无法「先做完能做的部分并把状态推进一步」，人工无法区分「该拒」与「待补测」。

### 🔴 F3　无领取/租约机制

两个 Agent 可同时审查同一条，各自提交，产生重复或冲突状态。

### 🔴 F4　无幂等提交

提交后若响应丢失（网络超时/进程崩溃），Agent 无法判断是否已生效，重试有重复提交风险。

### 🔴 F5　无状态/历史回读

条目一旦离开 `pending` 即无法再查询。注意：`FirmwareReviewDetailVO` **已含 `agentReviewResult` 字段**，
说明服务端已存在该数据，只是未对 Agent 开放读取。崩溃恢复与对账因此无法完成。

### 🟠 F6　设备标识为非结构化文本

`deviceNames: ["Chain DualKey"]` 是自由文本，而硬件侧使用机器可读的设备型号标识。
两侧无可靠关联键 → **自动选机无法实现**，这是「实机强制」在当前流程中的最大阻塞。

### 🟠 F7　`allowedActions` 未区分 Agent 与人工权限

实测待审对象返回 `["VIEW","APPROVE","REJECT"]`，Agent 因此拿到与人工审核者等价的放行/拒绝权。

### 🟠 F8　结论容量不足

`conclusion` 上限 200 字符，无法承载审查证据、命中片段、失败日志引用。

### 🟡 F9　`status` 枚举未公开

`FirmwareReviewResultVO` 返回 `beforeStatus/afterStatus`，但 OpenAPI 未枚举取值，
`passed` 与最终状态的映射无法从文档确认。

### 🟡 F10　OpenAPI 声明与实际鉴权不一致

4 个 Agent 接口把 `X-WebBurner-Agent-Token` 声明为 `required: false`，且**未声明任何 `security` scheme**，
但实际缺失即 401。依据文档生成的客户端会漏带 token。

### 🟡 F11　重复 BIN 与声明设备矛盾，建议加服务端一致性校验

实测两条待审版本的 `binFile.sha256` **完全相同**，但 `deviceNames` 不同，
且 BIN 文件名指向的芯片/机型与 `deviceNames` 不一致。建议服务端在提交入口做基本一致性提示。

---

## 5. 期望的目标流程

我方建议把审查拆成**可多次、按阶段回写**的模型：

```
PENDING
  → AGENT_REVIEWING          (Agent 已领取)
  → AGENT_PARTIAL            (已完成部分阶段，如内容 + 静态)
  → AGENT_REVIEWED           (Agent 能做的都已完成)
  → PUBLISHED / REJECTED     (最终由人工或策略决定)

阶段划分：
  CONTENT   内容合规（详情/描述/命名/分类/来源）
  STATIC    静态固件检查（格式、目标芯片、版本、SHA-256 一致性）
  HARDWARE  实机烧录 + 启动 + 串口/屏幕/功能验证（强制）
```

**核心收益**：Agent 跑完 `CONTENT` + `STATIC` 即可把状态推进到 `AGENT_PARTIAL`，
**人工只需处理「内容有问题」与「实机未跑」两类**，这正是降低人工量的关键。

---

## 6. 需求清单

### P0 — 不实现则无法安全自动化

| 编号 | 需求 | 对应问题 |
| --- | --- | --- |
| R1 | 引入审查阶段，支持**分阶段提交**与**状态推进** | F2 |
| R2 | 引入**领取/租约**（claim + TTL + release） | F3 |
| R3 | 提交支持**幂等键**，重复提交返回首次结果 | F4 |
| R4 | 开放**状态/历史回读**，列表支持按状态、阶段、更新时间过滤 | F5 |
| R5 | 支持**证据回传**（结构化 findings 或 evidence URL） | F8 |
| R6 | **设备标识结构化**（稳定 modelId / SKU） | F6 |
| R7 | 明确 **`passed` ↔ `afterStatus` 映射**与拒绝原因码 | F9 |

### P1 — 可靠性与可运维

| 编号 | 需求 | 对应问题 |
| --- | --- | --- |
| R8 | 状态变更支持 **webhook 或长轮询**（减少轮询） | — |
| R9 | `allowedActions` 区分 **Agent 权限**与人工权限 | F7 |
| R10 | 明确 `downloadUrl` 契约（是否签名、有效期） | F1 |
| R11 | 提交入口增加 **BIN 一致性校验**（同 hash 重复、机型与文件名矛盾） | F11 |

### P2 — 体验优化

| 编号 | 需求 | 对应问题 |
| --- | --- | --- |
| R12 | `findings[].code` 提供**固定枚举**，便于聚合统计 | F8 |
| R13 | `conclusion` 放宽长度，或拆为 `summary`（短）+ `detail`（结构化） | F8 |
| R14 | 明确限流语义（`429` + `Retry-After`） | — |
| R15 | 文档补充：CDN 支持 `HEAD` 与 `Range`（实测 `Accept-Ranges: bytes`、`206`），Agent 可预检大小与断点续传 | — |

---

## 7. 接口变更建议（可直接评审）

> 本节内容已同步为机器可读版本：`agent-review-api-changes.openapi.yaml`。
> 可直接合并进现有 OpenAPI 定义，或作为编码 Agent 的实现输入。

### 7.1 领取任务

```http
POST /api/v1/integrations/firmwares/agent-review/firmware-reviews/{versionId}/claim
Content-Type: application/json

{ "owner": "m5agent/review-worker-1", "ttlMs": 600000 }
```

```jsonc
// 200
{ "code": 200, "data": {
    "leaseId": "lease-…",
    "token": "…",              // 仅返回一次，服务端只存哈希
    "expiresAt": "2026-10-16T08:00:00Z"
} }
// 409 已被他人领取
{ "code": 409, "msg": "already claimed",
  "data": { "owner": "…", "expiresAt": "…", "remainingMs": 120000 } }
```

续租 / 释放：

```http
POST   /api/v1/integrations/firmwares/agent-review/{kind}/{id}/claim/renew
DELETE /api/v1/integrations/firmwares/agent-review/{kind}/{id}/claim
X-Review-Lease: <token>
```

### 7.2 分阶段提交（替代/补充现有二值提交）

```http
POST /api/v1/integrations/firmwares/agent-review/firmware-reviews/stages
X-Review-Lease: <token>
Idempotency-Key: <uuid>
Content-Type: application/json
```

```jsonc
{
  "versionId": "2110991110056239106",
  "stage": "CONTENT",              // CONTENT | STATIC | HARDWARE
  "result": "PASS",                // PASS | FAIL | NOT_RUN | PARTIAL
  "contentHash": "<bin sha256 或资料内容 hash>",
  "findings": [
    { "code": "DESC_VIOLENCE", "severity": "BLOCK",
      "field": "versionDescription", "detail": "…", "excerpt": "…" }
  ],
  "evidenceUrl": "https://<内部对象存储>/…",   // 可选
  "agent": { "name": "m5agent", "version": "0.1.0" }
}
```

```jsonc
// 200
{ "code": 200, "data": {
    "versionId": "…",
    "beforeStatus": "PENDING",
    "afterStatus": "AGENT_PARTIAL",     // 由服务端根据已完成阶段推导
    "stages": { "CONTENT": "PASS", "STATIC": "PASS", "HARDWARE": "NOT_RUN" },
    "replayed": false
} }
```

### 7.3 状态与历史回读

```http
GET /api/v1/integrations/firmwares/agent-review/firmware-reviews/{versionId}
GET /api/v1/integrations/firmwares/agent-review/firmware-reviews?status=&stage=&updatedAfter=&pageNum=1&pageSize=20
```

```jsonc
{ "code": 200, "data": {
    "versionId": "…",
    "status": "AGENT_PARTIAL",
    "stages": { "CONTENT": "PASS", "STATIC": "PASS", "HARDWARE": "NOT_RUN" },
    "agentReviewResult": "…",
    "reviewHistory": [
      { "stage": "CONTENT", "result": "PASS", "at": "2026-10-16T07:30:00Z",
        "agent": "m5agent/0.1.0", "operator": "agent" }
    ]
} }
```

### 7.4 幂等提交（最终结论）

```http
POST /api/v1/integrations/firmwares/agent-review/firmware-reviews
Idempotency-Key: <uuid>
{ "versionId": "…", "passed": true, "conclusion": "…",
  "reasonCode": "AGENT_HW_PASS", "evidenceUrl": "…" }
```

```jsonc
{ "code": 200, "data": {
    "versionId": "…", "beforeStatus": "AGENT_REVIEWED", "afterStatus": "…",
    "replayed": false,            // true = 命中幂等键，返回首次结果
    "requestId": "…"              // 建议作为稳定幂等/对账标识
} }
```

### 7.5 建议的状态枚举

```
PENDING | AGENT_REVIEWING | AGENT_PARTIAL | AGENT_REVIEWED
| PUBLISHED | REJECTED | WITHDRAWN
```

### 7.6 建议的拒绝原因码

```
DESC_VIOLENCE | DESC_PORN | DESC_ILLEGAL | DESC_AD | DESC_EMPTY | DESC_PLACEHOLDER
DEVICE_MISMATCH | BIN_HASH_MISMATCH | BIN_FORMAT_INVALID
FLASH_FAILED | NO_BOOT_LOG | FUNCTION_TEST_FAILED | NO_MATCHING_HARDWARE
```

---

## 8. 安全要求（请务必配合）

1. **凭据**：`X-WebBurner-Agent-Token` 请**按环境签发并可轮换**，不要使用长期固定值；
   任何文档、代码、日志、工单中都不应出现该 token 明文。
   > 本次联调过程中该 token 曾在我方会话内出现，**建议一并轮换**。
2. **最小权限**：Agent token 仅保留 4 个 agent-review 接口权限，不要扩展到 admin / 删除 / 下架。
3. **审计**：每次提交建议记录 `requestId`、调用方标识、阶段、结论，便于事后追责与回滚。
4. **证据**：若开放 `evidenceUrl`，请明确访问控制与保留期限。

---

## 9. 兼容性与迁移建议

- R1（分阶段）与现有二值提交**可并存**：保留旧接口，新增 `/stages`；旧接口内部映射为「一次性完成全部阶段」。
- R2/R3（租约与幂等）建议**先做成可选参数**：未携带时行为与现状一致，避免影响已有调用方。
- R4（回读）为纯新增，无兼容风险。
- 若短期只能改一项，请优先实现 **R1 + R2 + R3 + R4 的组合包**，它同时解决人工量、并发与对账三个问题。

---

## 10. 联调验收清单

| 编号 | 联调项 | 判定 |
| --- | --- | --- |
| V1 | Agent token 调用 4 个接口成功，错误 token 返回 401 | ✅ 现已满足 |
| V2 | 两个客户端同时 claim 同一条，第二个返回 409 | 待实现 |
| V3 | 同一 `Idempotency-Key` 提交两次，返回相同结果且 `replayed=true` | 待实现 |
| V4 | 分阶段提交后 `afterStatus` 正确推进（`PENDING→AGENT_PARTIAL→AGENT_REVIEWED`） | 待实现 |
| V5 | 回读接口能查到已提交历史与各阶段结果 | 待实现 |
| V6 | 缺少 `X-Review-Lease` 或租约过期时提交被拒 | 待实现 |
| V7 | `passed=true/false` 与 `afterStatus` 的映射与文档一致 | 待确认 |
| V8 | `deviceNames`/`deviceModels` 能唯一映射到硬件侧设备标识 | 待实现 |

---

## 11. 需要贵方确认的问题

1. `passed=true/false` 对应的 `afterStatus` **具体取值**是什么？是否会触发上架/邮件？
2. 同一 `versionId` **重复提交**当前行为是什么（报错 / 覆盖 / 二次状态转移）？
3. `currentVersionUpdated` 在什么条件下为 `true`？
4. `status` 的完整枚举与状态流转图能否提供？
5. `binFile.downloadUrl` 是否**签名/带有效期**？是否可长期稳定提供？
6. 后续是否会为 Agent 开放 `/api/v1/firmwares/{id}/versions/{id}/download`？
7. `deviceNames` 是否有对应的**机器可读设备编码**（SKU / modelCode）可直接提供？
8. 内容审查是否有**官方词表或判定口径**？是否需要人工复核与申诉通道？
9. 是否接受「实机未跑」作为**非拒绝**的中间状态（`AGENT_PARTIAL`）？
10. 是否可在服务端增加**同 sha256 重复提交**与**机型/文件名一致性**的提示校验？

---

## 12. 附录：本次实测的接口事实摘要

| 项 | 结果 |
| --- | --- |
| `GET /v3/api-docs` | `200`，97 path，无需鉴权 |
| Agent token 错误/缺失 | `401 {"code":401,"msg":"Agent接口令牌不正确"}` |
| `/api/v1/admin/*` + Agent token | `401 {"code":401,"msg":"请先登录"}` |
| 待审固件版本 | `total=2`，`status=PENDING`，`allowedActions=[VIEW,APPROVE,REJECT]` |
| 待审资料修订 | `total=3`，`revisionType ∈ {VERSION, PROJECT}` |
| `/…/versions/{versionId}/download` + Agent token | `401`（需 JWT） |
| `binFile.downloadUrl` 匿名访问 | `200`，`Content-Length=8384512`，支持 `Range`（`206`） |
| 下载 BIN 复算 SHA-256 | 与声明**一致**（`1d79fd19…323437`，8 384 512 字节） |
| 请求头声明 | OpenAPI 标 `required: false` 且未声明 `security` scheme，与实际不符 |

---

## 13. 我方当前进度声明（避免误解）

- ✅ 已完成：接口核对、内容审查与静态检查流程设计、BIN 下载与 SHA-256 校验验证、设备选型逻辑。
- ⛔ **未完成**：实机烧录与运行验证——因当前待审条目**无匹配设备**，且流程尚未获实机授权。
- ⛔ **未提交任何审核结论**，未对现网数据做任何写操作。

因此本文是**接口需求与对接说明**，不构成任何「已通过实机验证」的结论。

---

*如需更详细的技术材料（含我方审查流程状态机、证据结构定义、只读探针脚本），可另行提供。*

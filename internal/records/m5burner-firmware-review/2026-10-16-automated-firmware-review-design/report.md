# 自动化固件审查设计与只读验证报告

## 1. 背景与目标

用户要求设计一套从“发现待审任务”到“实机验证并提交审核结果”的自动化固件审查流程，并给出可交付
Skill。审查标准为两条：**内容合规**（详情/描述不得含暴力、色情等违规内容）与**实机运行强制**
（必须能在真实设备上烧录运行才可放行）。本阶段明确要求保持只读。

## 2. 方法

1. 读取固件服务端 `/v3/api-docs`（97 条 path），提取全部 `agent-review` 相关接口与 schema。
2. 用 Agent token 对 4 个 Agent 接口做只读调用，记录真实返回与鉴权边界。
3. 读取测试中心源码与 API 文档，记录任务/租约/artifact/串口/相机契约。
4. 匿名只读查询测试中心 `overview` 与 `nodes`，记录真实设备池。
5. 编写并运行只读探针，验证「发现 → 下载 → SHA-256 校验 → 选机匹配」可落地。
6. 形成设计文档与可交付 Skill 骨架。

**本阶段未执行任何写操作**：没有烧录、复位、上电、REPL、租约申请或结论提交。

## 3. 关键发现

### 3.1 下载路径与预期不同

固件服务端提供了 `GET /api/v1/firmwares/{firmwareId}/versions/{versionId}/download`，但实测
**只带 Agent token 时返回 401「请先登录」**——该接口属于 Web 端 JWT 鉴权，Agent token 不被接受。
可用路径是待审对象自带的 `binFile.downloadUrl`（CDN 直链），实测匿名 `HTTP 200`。

若照接口名直连下载，整条流程会在第一步卡死。这是一个“按名字猜语义会踩坑”的实例。

### 3.2 BIN 与声明一致（可验证）

实际下载 8384512 字节，复算 sha256 =
`1d79fd1909f591b9a3535da4994bf6a3704cddedc57ceb98494f0af5bb323437`，与待审对象声明的
`fileSize` / `sha256` 完全一致。这证明“用服务端声明的 hash 校验实际烧录的 BIN”这一硬要求可实现。

### 3.3 Agent Review API 能力缺口（决定性）

| 需求 | 服务端现状 |
| --- | --- |
| 任务领取 / 租约 | **无** |
| 幂等提交 | **无** |
| 审核历史 / 状态回读 | **无** |
| 单条详情查询 | **无**（只有 pending 列表） |
| 证据上传 | **无**（只有 ≤200 字符 conclusion） |

→ 只能做“本地单写者 + 本地 TTL 租约 + 提交前重查”的弱幂等；多机并发与“已提交未记录”无法根治。

### 3.4 设备匹配不成立（当前样本）

待审条目标称设备为 Chain DualKey / Air Quality，而测试中心 5 个节点的 `target.display_name`
为 matrix / corep4 / sticks3 / stopwatch / (未知)。其中 corep4 又被备注标记「已被借出，勿分配」。

因此按“实机强制且 fail-closed”策略，**这两条当前无法放行**。此外这两条待审对象的 BIN 文件名
指向 sticks3 UIFlow2 镜像，与声明的设备名本身就不一致——属于内容/一致性审查应当命中的问题。

### 3.5 测试中心无鉴权（暴露风险）

匿名即可读取测试中心 `overview`/`nodes`。审查 Agent 若直连，将同时获得“看全部设备 + 烧录”的能力，
违反最小权限。因此设计中引入 Broker：凭据与写权限只存在于 Broker，Agent 只拿窄接口。

## 4. 交付物

`code-skill/firmware-review-agent/`：

- `SKILL.md`：职责边界、流程、状态机、错误分类、证据规范、验收。
- `references/api-contract.md`：实测接口契约（含 401 行为与“不存在的接口”）。
- `references/evidence-schema.json`：`result.json` JSON Schema。
- `references/review-policy.md`：内容规则、实机门槛、设备匹配、审批边界、结论文本规范。
- `scripts/review_probe.py`：只读探针（发现 / 下载校验 / 选机），本记录中已实跑。

完整设计文档见 `evidence/design.md`。

## 5. 验证结果

| 项 | 状态 | 说明 |
| --- | --- | --- |
| 待审发现 | PASS | 真实拉取 2 条待审固件版本、3 条待审资料修订 |
| 下载 + SHA-256/大小校验 | PASS | hash 与 size 双匹配 |
| 设备匹配 | FAIL（符合预期） | 声明的设备在池中无匹配；借出节点被正确排除 |
| 实机烧录/复位/上电/串口/屏幕 | NOT RUN | 设计阶段只读，未获授权 |
| 提交审核结论 | NOT RUN | 未提交 |

## 6. 未覆盖项与风险

- **未验证** `passed=true/false` 与 `afterStatus` 的真实映射（schema 未枚举状态值）。
- **未验证**重复提交同一 `versionId` 的行为。
- 无匹配硬件时是否直接 `passed=false` 属**策略决策**，需用户确认。
- “单机弱幂等”在多 Agent 并发场景下不足，需要服务端补幂等键与租约。

## 7. 建议的下一步

1. 与 Burner 服务端确认：幂等键、领取/租约、审核历史与证据上传四项能力的排期。
2. 用**一个真正匹配设备的样本**做首轮受控实机验证（需显式授权），确认 `afterStatus` 映射。
3. 明确“无匹配硬件”策略与内容审查的词表/模型口径。

---

## 8. 追加交付（2026-10-16，同任务延续）

应要求产出可直接转发给 M5Burner 服务端研发的对接材料，见 `deliverable/`：

- `M5Burner-AgentReview-对接文档.md` —— 人读主文档（现状实测、11 项问题、P0/P1/P2 需求、
  接口样例、安全要求、联调验收清单、10 个待对方确认的问题）。
- `agent-review-api-changes.openapi.yaml` —— OpenAPI 3.1 变更片段（5 个 path / 21 个 schema，
  经 YAML 解析校验），可直接合并进现有定义或作为编码 Agent 的实现输入。

交付形式取舍：面向 Agent 驱动的研发方，**Markdown + OpenAPI 片段**优于 PDF；
PDF/HTML 仅作留档（未纳入本记录）。

本追加未新增任何实测结论，全部沿用 §3–§5 的只读实测事实。

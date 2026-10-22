# 自动化固件审查（Burner Agent Review × Device Test Center / esp-emulator）设计

> **2026-10-22 更新**：执行门槛由“必须真机”改为“**模拟器或真机**”。
> 模拟器侧真实 API、设备覆盖和 smoke 证据见
> [ESP-EMULATOR-INTEGRATION.md](ESP-EMULATOR-INTEGRATION.md)。
>
> **2026-10-20 更新**：现网已新增 claim 与 idempotency 字段，pending 行新增
> `deviceCodes`。仍缺单条详情、审核历史、分阶段结果、证据上传和显式
> release/renew。当前 API/仿真实测见 [API-DELTA-2026-10-20.md](API-DELTA-2026-10-20.md)。

- 版本：v0.2（模拟器执行通道已接入设计）
- 日期：2026-10-22
- 状态：**设计 / 模拟器 smoke 已通过 / 实机未运行**。本文所有“已验证”结论都来自对真实接口的只读或虚拟设备调用；
  所有“待确认”结论都明确标注，禁止当作事实使用。
- 保密：本文档不含 token。内网地址、节点 ID、固件 ID 仅出现在会话内，不得进入公开仓库/记录。

---

## 0. 结论（先看这里）

1. **Burner Agent Review API 已具备“待审发现 + claim + 幂等提交”的基础，但仍不够支撑完整可信审查。**
   2026-10-20 现网已有 claim、leaseToken、idempotencyKey 和 `deviceCodes`；仍缺审查证据上传、
   审核历史、单条详情、分阶段结果、显式 release/renew 和状态回读。这些必须由本地 Review Adapter
   补足，且可靠性上限仍受“提交后无法回读历史”限制。

2. **固件下载不能走 `/api/v1/firmwares/{firmwareId}/versions/{versionId}/download`。**
   已实测：该接口只带 Agent token 时返回 `HTTP 401 {"code":401,"msg":"请先登录"}`，
   **Agent token 不被接受**；它需要 WebBurner 的 JWT `bearerAuth`。可用的路径是待审对象自带的
   `binFile.downloadUrl`（CDN 直链，实测无鉴权 `HTTP 200`）。

3. **SHA-256 校验可行且必须做两次。** 已实测：从 `binFile.downloadUrl` 实际下载得到
   8384512 字节、sha256 `1d79fd19…323437`，与接口返回的 `fileSize`/`sha256` 完全一致。
   第二次校验发生在把同一个 BIN 上传到测试中心 artifact 时（`X-Sha256`，不匹配返回 `422`）。

4. **执行验证改为“模拟器或真机”，模拟器不是前置，而是独立放行通道。**
   `esp-emulator` 已有 12 台可创建的 QEMU 设备 + Tab5 partial；StickS3 reference smoke 已完成
   flash/serial/frame/QOM 验证。只要目标 profile 匹配、应用真正就绪、所需检查通过，即可给
   `SIM_VERIFIED` 并 `passed=true`。

5. **`session.state=running` 不等于应用就绪。** 实测 `running` 时串口只有 ESP-ROM、截图为全黑；
   约 8 秒后才出现 UIFlow2 首帧。审查必须以串口 marker、非空 framebuffer 或显式 readiness
   条件作为应用就绪门槛。

6. **模拟器 1.1.0 已补齐审查核心能力。** readiness、evidence ZIP、静态固件分析、
   QOM 枚举/快照/diff、flash 快照/diff、事件、artifact 管理、v1 目录增强和旧 API 鉴权均已实测；
   仍缺网络模拟、session 跨重启和不可信固件隔离，Tab5 仍有外设缺口。

7. **服务端已有 claim，但没有显式 release/renew，只能等租约到期。**
   提交已支持 idempotencyKey，可降低重复提交风险；但若响应丢失且没有状态查询，仍无法确认
   上一次提交结果，需要本地 intent/journal 和 `SUBMIT_UNKNOWN` 人工兜底。

8. **测试中心控制面无鉴权（已实测匿名 `GET /api/v1/overview` 返回 200）。** 因此审查 Agent
   **绝对不能直连测试中心**；必须经过一个持有凭据、强制执行策略的本地 Broker，并且写设备动作
   仍要经过审批边界（参考 `device-test-agent` 的 `device.flash_and_test → require_approval` 模型）。
   `esp-emulator` 的 `/api/v1` 支持 optional Bearer，但 `/api/peripherals` 等目录接口仍在鉴权范围外；
   LAN 部署时必须统一鉴权或只监听 仅本机回环。

---

## 1. 真实接口核对结果（2026-10-20 更新）

### 1.1 Burner 服务端（Spring Boot，`AjaxResult` 风格）

| 项 | 实测结果 |
| --- | --- |
| OpenAPI | `GET /v3/api-docs` → 200，99 条 path，6 条 Agent Review path，无需鉴权 |
| Agent 鉴权 | `X-WebBurner-Agent-Token`；缺失或错误 → `401 {"code":401,"msg":"Agent接口令牌不正确"}` |
| Admin 鉴权 | `/api/v1/admin/*` 需要 JWT `bearerAuth`；**Agent token 无效**（实测 401「请先登录」）|
| 待审固件版本 | `GET /api/v1/integrations/firmwares/agent-review/firmware-reviews/pending` → 实测 3 条；claim 后变 2 条 |
| 待审资料修订 | `GET /…/agent-review/firmware-project-revisions/pending` → 实测 2 条 |
| 领取任务 | 两个 `*/claim` 接口；实测固件 claim HTTP 200，返回 leaseId/token/expiresAt |
| 幂等提交 | Request schema 已含 `idempotencyKey`，响应含 `replayed` |
| 提交上限 | `conclusion` 最长 200 字符 |

待审固件版本实测返回（字段与 swagger schema `FirmwareReviewDetailVO` 一致）：

```jsonc
{
  "firmwareId": "...", "versionId": "...",
  "firmwareName": "ces123", "versionName": "111",
  "firmwareDescription": null, "versionDescription": null, "sourceUrl": null,
  "deviceNames": ["Air Quality"],
  "deviceCodes": ["AIR_QUALITY"],
  "status": "PENDING", "visibility": "PUBLIC",
  "allowedActions": ["VIEW", "APPROVE", "REJECT"],
  "agentReviewResult": null, "reviewReason": null,
  "uploadedAt": "2026-10-16T15:07:56+08:00",
  "binFile": {
    "fileName": "uiflow-…-sticks3-v2.4.6-20260623.bin",
    "fileSize": 8384512,
    "sha256": "1d79fd19…323437",
    "downloadUrl": "https://<cdn>/…/bin/<id>.bin"
  }
}
```

待审资料修订实测返回（`FirmwareProjectRevisionDetailVO`）：含 `revisionType`（实测值 `VERSION` / `PROJECT`）、
`baseVersionId`、`currentVersion{versionName,versionDescription,publishTime,visibility,status}`（实测 `status=PUBLISHED`）、
`submitter`、`current{}` 与 `proposed{}`（`ProjectMaterialVO`：`firmwareName/visibility/firmwareDescription/versionDescription/sourceUrl/coverUrl`）、
`proposedVersionDescription`、`allowedActions`。实测 `firmwareDescription`/`versionDescription` 是
**Markdown JSON 字符串**，形如 `{"format":"markdown","content":"11"}` —— 内容审查必须解析它，而不是按纯文本匹配。

提交响应 schema（`FirmwareReviewResultVO`）：
`versionId / beforeStatus / afterStatus / reason / currentVersionUpdated / emailQueued / agentReviewResult`。
资料修订版本（`FirmwareProjectRevisionReviewResultVO`）：`revisionId / firmwareId / beforeStatus / afterStatus / reason / agentReviewResult`。

> **可用性小结**：Agent token 只能访问 4 个接口（2 个 pending + 2 个 submit），其余全部分离。
> 因此**服务端状态只能通过提交响应里的 `beforeStatus/afterStatus` 观察到一次**，
> 之后无法再查询该版本状态。

### 1.2 测试中心（`center_server` v0.1.7）

| 能力 | 实测/文档结论 |
| --- | --- |
| 鉴权 | **无**。匿名 `GET /health` 200、`GET /api/v1/overview` 200 |
| 设备池 | 5 节点，全部 `online=true / node_state=idle / allocatable=true`；`target_state_effective=unknown` |
| 设备身份 | 节点 `target.display_name` 实测为：`matrix`、`corep4`、`sticks3`、`stopwatch`、`(未知)` |
| 借用状态 | 其中 `corep4` 备注「已被借出，勿分配」→ **必须在选机阶段排除**（这是本地备注，不是接口字段） |
| 已有固件备注 | `sticks3` / `stopwatch` 备注记录了 UIFlow2 v2.5.3 + artifact id + sha256 + 抓拍日期 |
| 租约 | `POST /api/v1/leases/acquire`（可按 `node_id` 或 `profile_name` 原子选择，`token` 只返回一次，`X-Device-Lease`），renew/release，冲突 `409 node_reserved` |
| Artifact | `POST /api/v1/artifacts` 登记 `{name,kind,sha256,size,metadata}`；`PUT /content` 带 `X-Sha256`，不匹配 `422 sha256_mismatch` |
| 任务 | `POST /api/v1/tasks`（`flash_only` / `flash_and_smoke_test` / `manual_plan` / `repl_exec` / `reset_and_capture_boot` / `connect_preflight`），轮询到 `passed/failed/cancelled` |
| 串口断言 | `checks[].serial_expect{pattern,timeout_ms}`；`monitor_expect` 在 P4 本地未实现，由中台按串口日志匹配；超时 `failed/serial_expect_timeout` |
| 屏幕证据 | `serial_expect.camera_evidence{before_ms,after_ms,fps,limit,width,height,quality}` 预缓存低帧率帧；命中后取 `GET /api/v1/tasks/{task_id}/serial-camera-evidence` |
| 串口证据 | `…/serial/sessions`、`…/serial/log?mode=boot10|tail10|all`、SSE `…/serial/stream`；`uart_trusted` 要求 DUT 有供电 |
| 图像证据 | `POST …/camera/capture`（200 或 202+轮询 `…/camera/latest`）、`…/camera/latest.jpg`、frames |
| 测量证据 | `GET …/fixture-measurements`（INA3221：DC12VOUT/BATOUT/5VOUT） |
| 复位 | `POST /api/v1/nodes/{id}/reset` → 轮询 cmd → 读 `boot10`；持租约时用 `reset_and_capture_boot` 任务 |
| Flash 速率 | 默认 1500000；失败按 `1500000→921600→460800→230400→115200` 逐级降，**不得同速死循环** |
| **边界** | 无鉴权；`start_immediately` 只接受 `true`；monitor `running` ≠ DUT 可用；`task.state=passed` ≠ 应用功能 PASS |

### 1.3 审批模型（`device-test-agent`，作为审批边界参考）

- 默认受保护动作：`device.flash_and_test`、`device.power`、`device.reset`、`device.repl`、
  `device.cancel`、`git.create_draft` → `require_approval`。
- 审批绑定 `(task_id, action_type, canonical_hash(parameters))`；**参数一变就必须重新审批**。
- 决策需要 `approve` scope；拒绝 → 任务 `failed`，并出报告。

---

## 2. 端到端流程

```
┌── Burner 侧（唯一真相源）─────────────────────────────────────────────┐
│ ① 发现：GET pending（固件版本 + 资料修订，分页）                        │
└──────────────────────────────────────────────────────────────────────┘
        │
        ▼
   ⓪ 本地单写者登记（Review Adapter）：item_key = kind:objectId:contentHash
      - 文件锁 + 本地 SQLite，TTL 租约 + 心跳；同一 item 只允许一个 worker
      - 已终态且 contentHash 未变 → 跳过（幂等；见 §6 局限）
        │
        ▼
   ① 内容审查（纯文本，无硬件）
      - 解析 Markdown JSON（firmwareDescription / versionDescription）
      - 违禁内容判定：暴力 / 色情 / 违法 / 引流等（规则 + 模型双通道）
      - 元数据完整性：设备名、分类、权限、来源、封面、描述非空
      - 命中违禁 → 直接 passed=false（不烧录）
        │
        ▼
   ② 静态固件检查（可选但推荐，仍无硬件）
      - 复算 sha256/size（下发前先算一次）
      - 文件类型（ESP 镜像魔数 0xE9）、chip/target 判定、分区表解析、字符串与版本号抽取
      - 与 deviceNames / 文件名 / 版本号做一致性比对（当前样本即不一致）
        │
        ▼
   ③ 选择执行通道：deviceCodes → 模拟器 device_id/SKU，或测试中心 DUT
      - 模拟器优先：creatable + 所需 features 全真 + 模型覆盖足够
      - 真机：online / idle / allocatable / 非 maintenance / 备注未标记借出
      - 两者都不可用 → fail-closed（无匹配时不得放行）
        │
        ├── 模拟器通道 ───────────────────────────────────────────────┐
        │   ④a 下载 + 校验：binFile.downloadUrl → 复算 sha256/size        │
        │      - 不一致 → quarantine，绝不进入下一步                     │
        │   ⑤a POST /artifacts → 源 BIN sha256                           │
        │   ⑥a POST /firmware（merged/segmented）→ padded firmware_id    │
        │   ⑦a POST /sessions（隔离虚拟 flash + TTL）                     │
        │   ⑧a wait：ready（serial/frame/最小像素，不能只看 running）     │
        │   ⑨a 采集：serial、frame、QOM list/snapshot、events、evidence   │
        │   ⑩a 功能断言 → SIM_VERIFIED / SIM_PARTIAL / FAIL              │
        │   ⑪a stop/purge，保留 evidence                                 │
        └─────────────────────────────────────────────────────────────┘
        │
        └── 真机通道 ─────────────────────────────────────────────────┐
            ④b 审批：flash/reset/power/repl，参数哈希绑定              │
            ⑤b POST /leases/acquire → lease_id + X-Device-Lease        │
            ⑥b POST /artifacts + PUT /content (X-Sha256)               │
            ⑦b POST /tasks（flash_and_smoke_test + serial/camera）      │
            ⑧b 采集：task、commands、events、串口、camera evidence      │
            ⑨b 功能断言 → HW_VERIFIED / FAIL                            │
            ⑩b 释放 lease；归档 evidence                               │
            └───────────────────────────────────────────────────────────┘
        │
        ▼
   ⑫ 功能判定：按检查项逐条判 PASS/PARTIAL/FAIL/NOT RUN
        │
        ▼
   ⑬ 组装证据包（§5 结构）→ 生成 conclusion（≤1000 字符）
        │
        ▼
   ⑭ 提交结论：POST agent-review/...（固件版本 / 资料修订 二选一）
      - 提交前**重查 pending**：条目仍在且 contentHash 未变才提交
      - 记录 intent / request / response / journal
        │
        ▼
   ⑮ 释放：DELETE /leases/{id} 或 DELETE /sessions/{id}；归档证据；写工作记录
```

### 2.1 证据分层（必须分开陈述，不得相互推断）

| 层 | 含义 | 证据来源 | 能证明什么 |
| --- | --- | --- | --- |
| L0 内容审查 | 详情/描述是否违规、字段是否完整 | pending JSON + Markdown 解析 | 只能否放行内容，不证明固件可用 |
| L1 静态固件检查 | BIN 格式/目标/版本/一致性 | 本地解析 BIN | 只能证明文件形态，不证明能跑 |
| L2 编译/格式/资源 | 镜像格式、分区表、大小约束是否合理 | 本地解析 + 可选构建 | 不证明实机行为 |
| L3 执行写入 | 真实或虚拟 flash 是否写入 | 真机 task `flash` + 回读；模拟器 `flash.transport/verified` | 证明写入路径成功，不等于应用正常 |
| L4 启动/串口 | 是否启动、日志内容 | 真机 `boot10/tail10`；模拟器 `serial` + `ready_marker` | 证明启动与串口行为 |
| L5 屏幕/图像 | 屏幕/外观是否符合预期 | 真机 camera evidence；模拟器 `frame.png` | 证明可见行为 |
| L6 功能 | 传感器/网络/核心功能 | 串口断言、REPL、协议帧、测量、QOM/寄存器 | 证明覆盖范围内功能正确性 |
| L7 审核结论 | Burner 侧状态 | 提交响应 `beforeStatus/afterStatus` | 证明服务端接受了结论 |

> 铁律：`task.state=passed` 只代表控制面计划执行完毕；模拟器 `session.state=running` 只代表
> QEMU/QMP 活着。**应用层 PASS 必须由 L4–L6 的证据单独支撑。**

### 2.2 验证等级

| 等级 | 含义 | 可否 `passed=true` |
| --- | --- | --- |
| `SIM_VERIFIED` | 目标 profile 匹配、flash verified、应用真正就绪、所需功能检查 PASS、模型覆盖足够 | **可以** |
| `HW_VERIFIED` | 真机烧录 + 启动 + 功能证据 PASS | **可以** |
| `SIM_PARTIAL` | 模拟器跑通，但存在必需能力/模型缺口 | 仅当缺口被明确移出本次范围并经批准 |
| `NOT_RUN` | 未执行 | 不可以 |
| `FAIL` | 已执行且失败 | 不可以 |

> `SIM_VERIFIED` 必须写明“模拟器验证”，不能写成“真实硬件验证”，也不能外推物理/射频/声学/功耗结论。

---

## 3. 接口映射（Agent 侧工具契约 ↔ 真实接口）

审查 Agent **不直连** Burner / 测试中心 / esp-emulator，只调用 Broker 的窄接口；Broker 才持有凭据。

| Agent 工具 | Broker 实现 | 真实接口 | 幂等/并发 |
| --- | --- | --- | --- |
| `review.list_pending(kind,page)` | 读 | `GET …/pending` | 只读 |
| `review.get_content(item)` | 读 | 同上（含 Markdown 解析） | 只读 |
| `lab.list_sim_devices()` | 读 | `GET /api/v1/devices`、`GET /api/peripherals/{device}` | 检查 creatable/features/coverage |
| `lab.upload_sim_artifact(path)` | 写 | `POST /api/v1/artifacts` | 以 sha256 为键；记录源 BIN sha |
| `lab.compose_sim_firmware(device,artifact)` | 写 | `POST /api/v1/firmware` | 记录 padded firmware_id 与 source artifact sha |
| `lab.create_sim_session(firmware,ttl)` | 写 | `POST /api/v1/sessions` | 202 异步；容量 429 |
| `lab.wait_sim_ready(id,cond)` | 读 | `POST /api/v1/sessions/{id}/wait` | **不能只等 running**；用 `ready` 条件与 `ready=true` |
| `lab.read_sim_serial(id)` | 读 | `GET /api/v1/sessions/{id}/serial` | 记录 offset/next_offset |
| `lab.capture_sim_frame(id)` | 读 | `GET /api/v1/sessions/{id}/frame.png` | 记录 sha256、宽高、时间 |
| `lab.read_sim_qom(id,path,prop)` | 读 | `GET /api/v1/sessions/{id}/qom` | 仅已知 path/property；需后续 list/snapshot |
| `lab.stop_sim_session(id)` | 写 | `DELETE /api/v1/sessions/{id}?purge=` | `purge=1` 会删证据，先归档 |
| `lab.list_devices()` | 读 | `GET /api/v1/overview`、`GET /api/v1/nodes` | 只读 |
| `lab.acquire_lease(profile,ttl)` | 写 | `POST /api/v1/leases/acquire` | 本地单飞 + TTL |
| `lab.upload_artifact(name,sha256,size,path)` | 写 | 测试中心 `POST /artifacts` + `PUT /content` | 以 sha256 为键去重 |
| `lab.run_task(spec)` | 写（需审批） | `POST /api/v1/tasks` | 本地串行；无可复用则失败 |
| `lab.read_serial(node,session,mode)` | 读 | `GET …/serial/log` | 只读 |
| `lab.read_evidence(task)` | 读 | `GET …/serial-camera-evidence` | 只读 |
| `lab.capture(node)` | 写（需审批） | `POST …/camera/capture` | 只读优先复用 latest |
| `lab.release_lease(id)` | 写 | `DELETE /leases/{id}` | 幂等（已释放=成功） |
| `review.submit(kind,id,passed,conclusion)` | 写 | `POST agent-review/…` | **弱幂等**，见 §6 |

**Broker 必须强制的不变量**

1. 未通过 `sha256 == binFile.sha256 && size == binFile.fileSize` 之前，任何模拟器或真机 `flash` 调用一律拒绝。
2. `flash` 只能烧 `binFile.downloadUrl` 对应的 artifact；不接受外部 URL 参数。
3. 设备白名单：模拟器排除 `creatable=false`、必需 feature=false、模型缺口未说明的 profile；真机排除
   `maintenance=true`、备注标记借出、`allocatable=false` 的节点。
4. 禁止暴露 `/api/v1/admin/*`、OTA、`/commands` 低层入口、node 注册/心跳、事件写入。
5. 每个写动作都写审计日志（脱敏），含 `item_key / sha256 / device_id / session_id / task_id / approval_hash`。
6. `simulator.firmware_id`（padded flash sha）与 `artifact_sha256`（源 BIN sha）必须同时记录，不能混用。

---

## 4. 缺口评估

### 4.1 可以直接使用

- 待审列表（固件版本 + 资料修订），含 `binFile.sha256/fileSize/downloadUrl` 与 `allowedActions`。
- `binFile.downloadUrl` 公开 CDN 直链（实测无鉴权 200）。
- 提交结论（`versionId`/`revisionId` + `passed` + `conclusion`），并回读 `beforeStatus/afterStatus`。
- 模拟器全链路：设备目录、content-addressed artifact、merged/segmented firmware、TTL session、
  虚拟烧录、串口、framebuffer、输入、QOM、reset、stop；StickS3 smoke 已通过。
- 测试中心全链路：租约、artifact（含 sha256 强校验）、任务、串口、相机、测量、复位。

### 4.2 需要本地适配器补足

| 缺口 | 本地适配方案 | 局限 |
| --- | --- | --- |
| 无 release/renew | 保存 `expiresAt`，到期前不重复 claim；崩溃后等待或人工处理 | 无法主动释放，可能占用队列 |
| 幂等结果无法回读 | 使用稳定 `idempotencyKey` + 本地 intent/journal | 响应丢失时仍可能只能转 `SUBMIT_UNKNOWN` |
| 无分阶段结果 | 本地按 CONTENT/STATIC/SIM/HARDWARE 分层记录 | 服务端仍只能收最终二值结论 |
| 无证据上传 | 本地 evidence 目录 + 工作记录仓库 | 证据不在服务端，审核人需另外拿到 |
| 无审核历史 | 本地 journal 记录每次提交 | 与服务端状态可能不一致，且无法回查 |
| 无单条详情 | 由 pending 列表取全量字段 | 条目离开 pending 后无法再取 |
| 无状态回读 | 只依赖提交响应的 `beforeStatus/afterStatus` | 提交失败重试时无法确认首次是否生效 |
| 模拟器 session 不持久化 | Broker 记录 job/session/证据摘要，重启后重建 session | 服务重启会丢 active session；不能恢复同一 QEMU 进程 |
| 模拟器 evidence 已可用 | `GET /sessions/{id}/evidence` 取 ZIP + manifest + SHA-256 | 仍需本地归档和长期保留策略 |
| 模拟器 QOM/flash diff 已可用 | `qom/list`、`qom-snapshot`、`qom/diff`、`flash-snapshot`、`flash/diff` | 快照存于 session，session 重启后不可恢复 |
| 模拟器无 network | 网络类固件转真机；非网络固件标注 `network=NOT RUN` | Wi-Fi/云/DNS/局域网行为无法在模拟器放行 |

### 4.3 必须由 Burner 服务端新增

1. **显式租约生命周期**：补 release/renew 和 conflict 错误语义；当前只有 claim + expiry。
2. **幂等结果回读**：保留 idempotencyKey 映射，并允许查询 `replayed`/历史。
3. **审核历史/详情查询**：`GET …/reviews/{versionId}`、`GET …/reviews?status=&since=`，返回状态、结论、时间、操作者。
4. **审查证据上传**：`POST …/reviews/{id}/evidence`（结构化 JSON + 附件），或至少允许 `conclusion` 携带证据 URL。
5. **状态机可见性**：明确 `passed=true/false` 对应的 `afterStatus` 枚举与是否触发邮件/上架。
6. **内容审核回执**：区分“内容不合规被拒”与“执行失败被拒”，便于统计与申诉。

### 4.4 风险分级

| 可以暂时接受 | 不能接受 |
| --- | --- |
| 本地弱幂等（单机单写者） | 未校验 sha256 就烧录 |
| 证据只存本地 | 用 `task.state=passed` 直接当应用 PASS |
| 无历史回查（靠本地 journal） | 审查 Agent 直连测试中心或持有 token |
| 无匹配模拟器/真机时 fail-closed（需用户确认策略） | 跳过模拟器/真机执行就 `passed=true` |
| 人工在 Burner 后台复核 | 批量自动 `passed=true` 且无人工抽检 |

---

## 5. 证据结构

```
records/<review-kind>/<item-id>/<UTC-ts>/
├── manifest.json                 # 索引 + 各文件 sha256
├── result.json                   # 最终结构化结论（含 passed/conclusion）
├── content-review.json           # L0：文本违规判定、命中的规则/片段摘要
├── static/
│   ├── firmware.sha256           # 本地复算（size + sha256）
│   ├── declared.json             # 服务端声明的 fileName/size/sha256
│   ├── esp_image_header.json     # 魔数/芯片/入口
│   ├── partition_table.txt
│   └── strings.txt               # 关键字符串（截断）
├── simulator/
│   ├── device-selection.json     # deviceCodes -> device_id/SKU -> coverage
│   ├── artifact.json             # 源 BIN sha256/size
│   ├── firmware.json             # padded firmware_id/sha256/header_magic
│   ├── session.json              # session 状态、flash transport/verified
│   ├── serial.log
│   ├── qemu.stdout / qemu.stderr
│   ├── frames/{frame-001.png,frames.json}
│   ├── qom/{snapshot-before.json,snapshot-after.json,diff.json}
│   ├── inputs.json
│   └── assertions.json
├── hardware/
│   ├── device-selection.json     # 候选节点、排除原因、最终节点（脱敏）
│   ├── lease.json
│   ├── approval.json             # action_type + params_hash
│   ├── task-create.json / task-final.json / task-timeline.json
│   ├── serial/{boot10.txt,tail10.txt,full.log}
│   ├── camera/{frame-*.jpg, frames.json}
│   ├── serial-camera-evidence.json
│   ├── measurements.json
│   └── assertions.json
├── submission/
│   ├── intent.json               # 提交意图（含 idempotency key）
│   ├── request.redacted.json
│   ├── response.json
│   └── journal.jsonl
└── agent/
    ├── skill-version.json
    └── run.log.jsonl             # 结构化、已脱敏
```

`result.json` 字段（对应需求第 6 条）：

```jsonc
{
  "schema_version": "1",
  "kind": "firmware_version",           // | "project_revision"
  "object_id": "<versionId|revisionId>",
  "firmware_id": "<firmwareId>",
  "content_hash": "<sha256 of normalized content+bin>",
  "firmware": { "sha256": "…", "size": 8384512, "file_name": "…" },
  "device": { "declared_names": ["…"], "device_codes": ["…"], "sim_device_id": "sticks3", "sku": "K150" },
  "execution_lane": "SIM_VERIFIED",      // SIM_VERIFIED|HW_VERIFIED|SIM_PARTIAL|NOT_RUN|FAIL
  "simulator": {
    "session_id_hash": "…",
    "firmware_id": "…",                  // padded flash sha
    "artifact_sha256": "…",             // source BIN sha
    "flash": { "transport": "esp-emu-esptool", "verified": true },
    "coverage": { "peripheral_status": "simulated", "missing": [] }
  },
  "test_center": { "task_id": "…", "lease_id": "…", "session_ids": ["…"] },
  "agent": { "skill": "firmware-review-agent", "version": "0.1.0", "run_id": "…" },
  "timing": { "started_at": "…Z", "finished_at": "…Z" },
  "static_checks": [ {"name":"hash_match","status":"PASS","detail":"…"} ],
  "hardware_checks": [ {"name":"flash","status":"PASS","detail":"…"},
                       {"name":"boot_serial","status":"PASS","detail":"…"},
                       {"name":"screen","status":"PARTIAL","detail":"…"} ],
  "simulator_checks": [ {"name":"flash_verified","status":"PASS","detail":"…"},
                        {"name":"app_ready","status":"PASS","detail":"first frame + serial marker"},
                        {"name":"qom_snapshot","status":"PARTIAL","detail":"single point only"} ],
  "errors": [ {"code":"SERIAL_EXPECT_TIMEOUT","retries":1} ],
  "retries": { "download":0, "flash":1, "serial":0, "submit":0 },
  "overall": "FAIL",                     // PASS|PARTIAL|FAIL|NOT RUN|REVIEW
  "passed": false,
  "conclusion": "…（≤1000 字符）",
  "server": { "before_status": "…", "after_status": "…" }
}
```

---

## 6. 并发 / 幂等 / 故障处理

### 6.1 状态机

```
DISCOVERED → CLAIMED → CONTENT_REVIEW → STATIC_CHECKS → DEVICE_SELECT
   → APPROVAL_PENDING → LEASED → DOWNLOADED → HASH_VERIFIED → ARTIFACT_UPLOADED
   → FLASHING → BOOTING → SERIAL_ASSERT → SCREEN_EVIDENCE → FUNCTION_TEST
   → EVIDENCE_READY → SUBMITTING → DONE

异常分支：
CONTENT_REVIEW 命中违规      → REJECTED_CONTENT → SUBMITTING(passed=false)
DEVICE_SELECT 无匹配         → BLOCKED_NO_DEVICE → SUBMITTING(passed=false)  *策略可配
HASH_VERIFIED 之前不一致     → QUARANTINED_HASH   → SUBMITTING(passed=false)
FLASHING/BOOTING 失败        → FAILED_HARDWARE    → SUBMITTING(passed=false)
SUBMITTING 结果未知          → SUBMIT_UNKNOWN     → 等待人工；本地 journal 记录
```

### 6.2 场景处理矩阵

| 场景 | 处理 | 重试 |
| --- | --- | --- |
| 待审列表请求超时 | 指数退避（1/2/4/8s，≤3 次） | 是 |
| CDN 下载失败/截断 | 断点/整包重下（≤3 次），每次复算 sha256 | 是 |
| **sha256/size 不匹配** | **立即隔离，绝不烧录**，`passed=false` | **否** |
| artifact 上传 `422 sha256_mismatch` | 视为本地文件损坏，重下重算；仍失败则隔离 | 1 次 |
| 节点 offline/busy/reserved | 换节点；无可用 → 短等待后放弃该轮 | 是（有上限） |
| 节点备注标记借出 | **永久排除**，不因空闲而复用 | 否 |
| 烧录失败（connect_failed） | 按速率阶梯降档重试，最多到 115200 | 是 |
| 串口无输出 | 先确认 `uart_trusted` 与供电；再复位一次；仍无输出 → FAIL | 1 次 |
| `serial_expect_timeout` | 判 FAIL；**不重复盲目烧录** | 否 |
| 相机证据缺失 | 屏幕项标 `NOT RUN`，不得推断 | 是（≤2 次 capture） |
| 任务卡 running_test | 读 `remaining_ms`，超时后 cancel 并记录残留硬件动作 | 否 |
| Agent 崩溃 | 本地租约过期后可被接管；重启后重查 pending 决定是否继续 | — |
| 提交超时/无响应 | **先重查 pending**：已消失 → 视为可能已提交，转 `SUBMIT_UNKNOWN` 等人工 | 谨慎 |
| 提交返回 4xx/5xx | 按幂等键记录；5xx 可重试 1 次，仍失败转 `SUBMIT_UNKNOWN` | 有限 |
| 服务端状态变化（被人工抢先处理） | 提交返回的 `beforeStatus` 非预期 → 记为冲突，不覆盖 | 否 |

### 6.3 幂等方案与其局限（**必须显式标注**）

`idempotency_key = sha256(kind + object_id + content_hash + policy_version)`

- 服务端现支持 `idempotencyKey` 并返回 `replayed`，比 2026-10-16 设计稿前进了一步。
- 本地仍使用文件锁 + journal，确保同一 key 在单机只提交一次。
- 因为仍无单条详情/历史回读，响应丢失后仍无法独立确认服务端最终状态。
- 因此设计上：**提交是整条链路唯一不可安全重试的步骤**，必须放最后一步，且只在证据齐全后执行。

---

## 7. Skill 结构（可交付）

```
skill/firmware-review-agent/
├── SKILL.md                       # 职责边界、流程、状态机、错误分类、验收
├── references/
│   ├── api-contract.md            # Burner + Device Center + esp-emulator 实测契约
│   ├── evidence-schema.json       # result.json 的 JSON Schema
│   └── review-policy.md           # 内容规则 + 模拟器/真机门槛 + 审批边界
└── scripts/
    ├── review_probe.py            # 只读探针：发现 + 下载 + 校验 + 选机（可安全运行）
    └── review_run.py              # 完整流程（默认 --dry-run，写设备需显式授权）
```

### 7.1 职责边界

**做**：发现待审、内容审查、静态检查、模拟器/真机选型、取证、组装证据、提交结论、归档。
**不做**：直连 Burner/测试中心/esp-emulator、持有 token、调 admin/OTA/低层命令、改生产配置、批量放行。

### 7.2 输入 / 输出

- 输入：`kind`（firmware_version | project_revision）、可选 `object_id`；策略文件（门槛、白名单）。
- 输出：`result.json` + evidence 目录 + 提交响应（脱敏）+ 工作记录。

### 7.3 工具调用契约

见 §3 表格。所有写动作返回 `{ok, code, retries, evidence_path}`；失败带错误码。

### 7.4 错误分类

`E_DISCOVERY` `E_DOWNLOAD` `E_HASH_MISMATCH` `E_NO_DEVICE` `E_DEVICE_UNAVAILABLE`
`E_SIM_UNAVAILABLE` `E_SIM_COVERAGE_GAP` `E_SIM_BOOT_TIMEOUT` `E_SIM_APP_NOT_READY`
`E_APPROVAL` `E_FLASH` `E_SERIAL_EMPTY` `E_ASSERT_TIMEOUT` `E_EVIDENCE_MISSING`
`E_POLICY_CONTENT` `E_SUBMIT` `E_SUBMIT_UNKNOWN` `E_INTERNAL`
每类标注 `retryable` / `terminal` 与是否允许再次烧录。

### 7.5 权限与审批边界

- 读：pending、emulator devices/peripherals、session serial/frame/qom、测试中心 overview/nodes/serial —— 免审批。
- 写（需审批，参数哈希绑定）：模拟器 session/flash/reset/input/stop；真机 flash、reset、power、repl、camera/capture、lease。
- 硬禁止：admin、OTA、`/commands` 低层、节点注册/心跳、事件写入、生产配置。

---

## 8. 验收标准

| 编号 | 验收项 | 判定 |
| --- | --- | --- |
| A1 | 只读发现 | 能列出 pending，字段与 swagger 一致 |
| A2 | 下载校验 | 本地 sha256/size 与服务端一致；不一致时拒绝烧录 |
| A3 | 选机正确 | 排除借出/维护/不可分配节点；无匹配时明确报告 |
| A4 | 审批绑定 | 参数变化必须重新审批（params_hash 不同） |
| A5 | 执行写入链路 | 模拟器 `flash.verified=true` + isolated copy，或真机 task 终态 + L3 证据完整 |
| A6 | 应用证据 | 模拟器必须出现串口 marker 或非空首帧；L4–L6 至少一层显式证据；否则最高 PARTIAL |
| A6b | 覆盖边界 | `SIM_VERIFIED` 必须证明所需 features 均为 true 且模型无必需缺口 |
| A7 | 证据完整 | `result.json` 通过 schema 校验，必备字段齐全 |
| A8 | 提交正确 | `passed`/`conclusion` 与证据一致；≤200 字符 |
| A9 | 故障恢复 | 模拟下载失败/设备离线/提交超时，行为符合矩阵 |
| A10 | 幂等 | 同一 item 重复运行不产生第二次本地提交 |

### 8.1 最小 smoke test（设计阶段可安全执行）

```bash
# 1) 只读探针：不烧录、不改任何状态
python3 scripts/review_probe.py --pending-only
# 2) 下载 + 校验（只读）
python3 scripts/review_probe.py --verify-bin --limit 1
# 3) 选机匹配（只读）
python3 scripts/review_probe.py --match-devices
# 4) 模拟器只读/虚拟 smoke（需显式确认，创建虚拟 session，不碰真机）
python3 scripts/review_probe.py --sim-smoke --device sticks3
```

判据：3 条都返回结构化 JSON，且 `--verify-bin` 的 `hash_match=true`。
**真机写设备（flash/reset/power/repl）在此阶段一律不执行**；模拟器 smoke 只创建隔离虚拟 session，
需用户确认后执行，并在结束后 stop/purge。

---

## 9. 待确认清单（不得当作事实）

1. `passed=true/false` 对应的 `afterStatus` 具体枚举值 —— swagger 未枚举；只能在首次真实提交时由
   响应 `beforeStatus/afterStatus` 观察。
2. 重复提交同一 `versionId` 是否报错、是否覆盖、是否二次转移状态 —— 未知。
3. `currentVersionUpdated` 的触发条件（是否所有通过都更新项目 currentVersion）—— 未知。
4. 内容审查的判定标准由谁定义、是否需要人工复核、是否有申诉通道 —— 未定义。
5. 无匹配模拟器/真机时是否 `passed=false`（fail-closed）还是挂起 —— **需用户决策**；
   当前策略为 fail-closed，但服务端应区分“未完成执行”与“内容/功能失败”。
6. 待审对象的 `deviceNames` 与 `binFile.fileName` 出现分歧时，以哪一方为准 —— 需业务确认。
7. `deviceCodes` 是否就是 SKU / 仿真器 `device_id`；需双方给出映射样例。
8. `SIM_PARTIAL` 是否允许对“不涉及缺失能力”的固件放行；建议允许，但必须在 conclusion 写明范围。
7. 测试中心凭据/审批由谁签发、审查 Agent 是否运行在 `device-test-agent` 任务内 —— 待定。

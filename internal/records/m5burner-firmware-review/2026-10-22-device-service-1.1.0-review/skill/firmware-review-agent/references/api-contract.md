# 实测接口契约（更新至 2026-10-22）

> 2026-10-20 re-probe: claim endpoints now exist; submissions require a lease token; idempotencyKey is supported; deviceCodes is available.
> Single-item detail/history/stages/evidence/release remain absent. See docs/API-DELTA-2026-10-20.md.
> 2026-10-22: esp-emulator device service was inspected and smoke-tested; see section C.

所有结论来自当日对真实服务的只读调用与 `/v3/api-docs`。**未实测的行为标注「待确认」。**

## A. M5Burner Agent Review

基址由 Broker 持有（`REVIEW_BROKER_URL` 下游）。鉴权头 `X-WebBurner-Agent-Token`。
实测：缺失或错误 → `HTTP 401 {"code":401,"msg":"Agent接口令牌不正确"}`。

统一响应外壳：`{ code, msg, rows?, total?, data?, requestId }`。

### A1 待审固件版本

```http
GET /api/v1/integrations/firmwares/agent-review/firmware-reviews/pending?pageNum=1&pageSize=20
```

`rows[]`（`FirmwareReviewDetailVO`）：

| 字段 | 说明 |
| --- | --- |
| `firmwareId` / `versionId` | 主键 |
| `firmwareName` / `versionName` | 名称 |
| `firmwareDescription` / `versionDescription` | **Markdown JSON 字符串**（见 A5） |
| `sourceUrl` | 开源地址（可空） |
| `categories[]` | `{categoryId, categoryName}` |
| `coverUrl` | 封面（可空） |
| `uploader` | `{userId, nickname}` |
| `deviceNames[]` | 声明支持的设备名 |
| `deviceCodes[]` | 机器可读设备编码（用于匹配模拟器/真机） |
| `uploadedAt` | `date-time` |
| `visibility` | 实测 `PUBLIC` |
| `status` | 实测 `PENDING` |
| `binFile` | `{fileName, fileSize(int64), sha256, downloadUrl}` |
| `reviewReason` / `agentReviewResult` | 待审时为 `null` |
| `allowedActions[]` | 实测 `["VIEW","APPROVE","REJECT"]` |
| `updatedAt` | `date-time` |

### A2 待审资料修订

```http
GET /api/v1/integrations/firmwares/agent-review/firmware-project-revisions/pending?pageNum=1&pageSize=20
```

`rows[]`（`FirmwareProjectRevisionDetailVO`）：`revisionId`、`revisionType`（`PROJECT`|`VERSION`）、
`firmwareId`、`baseVersionId`、`categories[]`、`baseSnapshotStatus`、`currentVersion`
（`{versionId,versionName,versionDescription,publishTime,visibility,status}`，实测 `status=PUBLISHED`）、
`submitter`、`status`、`reviewReason`、`agentReviewResult`、`submitTime`、`reviewTime`、
`current` / `proposed`（`ProjectMaterialVO`）、`proposedVersionDescription`、`allowedActions[]`。

`ProjectMaterialVO` = `{firmwareName, visibility, firmwareDescription, versionDescription, sourceUrl, coverUrl}`。

### A3 提交固件版本审核

```http
POST /api/v1/integrations/firmwares/agent-review/firmware-reviews
Content-Type: application/json

{
  "versionId": "...",
  "passed": true,
  "conclusion": "≤1000 字符",
  "leaseToken": "...",
  "idempotencyKey": "..."
}
```

必填：`conclusion`、`leaseToken`、`passed`、`versionId`；`idempotencyKey` 可选但强烈建议。
响应 `data`（`FirmwareReviewResultVO`）：
`versionId`、`beforeStatus`、`afterStatus`、`reason`、`currentVersionUpdated`、`emailQueued`、
`agentReviewResult`、`replayed`。

### A4 提交资料修订审核

```http
POST /api/v1/integrations/firmwares/agent-review/firmware-project-revisions
{ "revisionId": "...", "passed": true, "conclusion": "≤1000 字符", "leaseToken": "...", "idempotencyKey": "..." }
```

响应 `data`（`FirmwareProjectRevisionReviewResultVO`）：`revisionId`、`firmwareId`、
`beforeStatus`、`afterStatus`、`reason`、`agentReviewResult`。

### A5 描述字段真实格式（实测）

```json
{"format":"markdown","content":"11"}
```

→ 内容审查必须 `json.loads` 后取 `content`，再按 Markdown 处理；不能按纯文本直接匹配。

### A6 固件下载（**关键**）

- `GET /api/v1/firmwares/{firmwareId}/versions/{versionId}/download`
  → 实测**只带 Agent token 返回 401「请先登录」**；需要 JWT `bearerAuth`。**Agent 不可用。**
- ✅ 正确做法：用待审对象的 `binFile.downloadUrl`（CDN 直链）。实测 `curl -sL` → `HTTP 200`，
  8384512 字节，sha256 与声明一致。

### A7 不存在的能力（实测 swagger 无对应 path）

任务领取存在于 `*/claim`，提交已支持 `leaseToken` + `idempotencyKey`；但审核历史、单条详情、
证据上传、分阶段结果、显式 release/续租仍不存在。Agent token 只能访问 A1–A4 + claim。

## B. Device Test Center（center_server）

基址由 Broker 持有。**控制面当前无鉴权**（实测匿名 `GET /health`、`GET /api/v1/overview` 均 200）。

| 能力 | 接口 | 关键约束 |
| --- | --- | --- |
| 总览 | `GET /api/v1/overview` | 选机看 `online / node_state / allocatable / current_task_id` |
| 节点 | `GET /api/v1/nodes` | `target.display_name / profile_name / notes` 是选机身份依据 |
| 租约 | `POST /api/v1/leases/acquire` | 支持 `profile_name` 原子选机；`token` 只返回一次；`X-Device-Lease` |
| 续/释 | `POST /leases/{id}/renew`、`DELETE /leases/{id}` | 冲突 `409 node_reserved` |
| 登记 artifact | `POST /api/v1/artifacts` | `{name,kind,sha256,size,metadata}`；`kind=target_firmware` |
| 上传内容 | `PUT /api/v1/artifacts/{id}/content` | `X-Sha256`，不匹配 `422 sha256_mismatch` |
| 建任务 | `POST /api/v1/tasks` | `start_immediately` 只接受 `true` |
| 查任务 | `GET /api/v1/tasks/{id}`、`/commands`、`/api/v1/events?task_id=` | 轮询到 `passed/failed/cancelled` |
| 串口 | `GET /api/v1/nodes/{id}/serial/{sessions,log,stream}` | `mode=boot10|tail10|all`；`uart_trusted` 需 DUT 有电 |
| 图像 | `POST /api/v1/nodes/{id}/camera/capture`、`GET …/camera/latest.jpg` | 忙时 `409 node_busy`，用 `max_age_ms` 复用 |
| 时序证据 | `GET /api/v1/tasks/{id}/serial-camera-evidence` | 返回 `matched_pattern`、时间基准与带 `delta_ms` 的帧 |
| 测量 | `GET /api/v1/nodes/{id}/fixture-measurements` | INA3221：DC12VOUT/BATOUT/5VOUT |
| 复位 | `POST /api/v1/nodes/{id}/reset` | 或持租约用 `reset_and_capture_boot` 任务 |

命令型接口（`CommandView`）是异步的：POST/PUT 成功只代表已排队，必须轮询 `/api/v1/commands/{cmd_id}`
到 `done/failed/cancelled`。

task 类型：`flash_only`、`flash_and_smoke_test`、`manual_plan`、`repl_exec`、
`reset_and_capture_boot`、`connect_preflight`。

Flash 速率阶梯：`1500000 → 921600 → 460800 → 230400 → 115200`，**不得同速死循环**。

状态枚举：node `offline|registering|idle|busy|degraded|error|maintenance`；
target `unknown|disconnected|connected|bootloader|flashing|rebooting|running|test_running|test_passed|test_failed`；
task `created|assigned|preparing|downloading_firmware|flashing|rebooting_target|waiting_boot|running_test|collecting_result|passed|failed|cancelled`；
command `pending|dispatched|acked|running|done|failed|cancelled`。

## C. esp-emulator Device Service（2026-10-22，API 1.1.0 实测）

服务：`m5stack-device-service` v1.1.0；14 台设备登记，12 台 QEMU-backed ESP32 可创建；
Tab5 partial；CardputerZero 不支持；所有设备 `features.network=false`。

| 能力 | 接口 | 关键约束 |
| --- | --- | --- |
| 设备目录 | `GET /api/v1/devices` | 返回 `sku/device_codes/firmware_families/coverage/warnings` |
| 外设覆盖 | `GET /api/peripherals/{device}` | 已纳入鉴权；LAN 暴露需 token |
| 上传 artifact | `POST /api/v1/artifacts` | content-addressed；返回源 BIN `sha256/size` |
| artifact 列表/删除 | `GET /api/v1/artifacts`、`DELETE /api/v1/artifacts/{id}` | 不再是空 stub |
| 组合 firmware | `POST /api/v1/firmware` | merged/segmented；返回 padded flash sha |
| 静态分析 | `POST /api/v1/firmware/analyze`、`GET /api/v1/firmware/{id}/analysis` | 校验 ESP image/chip/partition/app descriptor |
| 创建 session | `POST /api/v1/sessions` | 202 异步；TTL；容量 429 + `Retry-After: 2` |
| 等待就绪 | `POST /api/v1/sessions/{id}/wait` | `ready` 支持 serial/frame/最小 PNG/非黑像素 |
| 串口 | `GET /api/v1/sessions/{id}/serial` | UTF-8 replace；保存原始日志 |
| 画面 | `GET /api/v1/sessions/{id}/frame.png` | 当前帧；`X-Frame-Width/Height` |
| 输入 | `POST /api/v1/sessions/{id}/input` | key/touch/longpress/drag |
| QOM | `GET/POST /qom`、`GET /qom/list`、`POST /qom-snapshot`、`GET /qom/diff` | 支持枚举、递归快照、diff |
| Flash | `GET /flash?format=sha256\|bin`、`POST /flash-snapshot`、`GET /flash/diff` | 当前镜像 hash/bin、快照与字节区间 diff |
| 证据 | `GET /sessions/{id}/evidence` | ZIP + `manifest.json` + 文件 SHA-256 |
| 事件 | `GET /sessions/{id}/events` | 事件字段为 `event`（不是 `type`） |
| 停止 | `DELETE /sessions/{id}` | `purge=1` 删除证据目录 |

### C1 关键语义

- **`ready=true` 可能早于 `state=running`。** 审查以 `ready` + 证据为准，不能只看 `running`。
- `firmware_id` 是补齐到 flash 大小后的 SHA；源 BIN SHA 是 `artifact_id`，两者必须同时记录。
- `events[]` 使用 `event` 字段。
- evidence ZIP 的 manifest 包含 session 时间线、device warnings、文件 SHA-256。
- QOM 单点值可能直接返回标量，也可能返回 `{"return": ...}`；调用方应兼容。
- 静态分析返回 `valid/errors/warnings`、bootloader、partition table、app images。
- `/api/peripherals` 等目录接口在配置 token 后同样要求 Authorization。
- 网络模拟仍 disabled；session 不跨服务重启；Tab5 partial；Core2 有 cache/PSRAM warning。
- `Firmware` 响应未直接回 `artifact_sha256`；应从 `source.artifact_id` 取源 BIN SHA。

### C2 仍建议新增/完善

- 网络模拟与 DNS/TCP/UDP/pcap 证据；
- 持久化 job/session + 幂等恢复；
- 不可信固件 VM/容器隔离、资源配额；
- `wait` 响应直接包含 frame metrics；
- `Firmware` 响应显式带 `artifact_sha256`；
- artifact/firmware 的引用计数、TTL GC 和保留策略；
- 多设备 warm pool / 多机调度。

## D. 待确认

- `passed=true/false` 对应的 `afterStatus` 枚举值（swagger 未枚举）。
- 重复提交同一 id 的行为。
- `currentVersionUpdated` 的触发条件。

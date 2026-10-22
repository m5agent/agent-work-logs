---
name: firmware-review-agent
description: "M5Burner 固件/资料修订的自动化审查：从 agent-review 待审队列发现条目，做内容合规与静态固件检查，通过受控 Broker 在 esp-emulator 或设备测试中心执行真实/虚拟烧录并采集串口、屏幕、QOM/寄存器与功能证据，组装结构化证据后提交 passed/conclusion。Use when Codex needs to review pending M5Burner firmware versions or project/version material revisions, verify a待审 BIN matches its declared SHA-256, or run a simulator-or-hardware acceptance test before approving a firmware submission."
---

# Firmware Review Agent

M5Burner 的固件上架审查。**内容合规 + 执行验证**双重门槛：

- 内容违规 → 不得 `passed=true`；
- 没有完成 **模拟器或真机** 执行验证 → 不得 `passed=true`；
- 模拟器与真机都不可用 → fail-closed，或按策略挂起。

> 设计与真实 API 事实见 `docs/DESIGN.md` 与 `docs/ESP-EMULATOR-INTEGRATION.md`。

## 硬性规则（违反即停止）

1. **绝不直连 Burner / 测试中心 / esp-emulator。** 只调用 Review Broker 的窄接口；
   token 只存在于 Broker 的安全配置中，不进入 Skill、提示词、日志、证据或回复。
2. **绝不跳过 SHA-256 校验。** 必须用服务端 `binFile.sha256` / `binFile.fileSize` 校验**实际下载的 BIN**；
   不一致 → 隔离，禁止烧录，禁止 `passed=true`。
3. **`running` / `task.state=passed` 都不是应用 PASS。** 模拟器必须额外满足串口 marker 或非空首帧，
   真机必须由串口/相机/协议/测量证据支撑；否则最高 `PARTIAL`。
4. **`SIM_VERIFIED` 只在覆盖足够时成立。** 目标 `device_id` 必须 `creatable=true`，本次必需 features
   为 true，模型缺口为空或已明确移出本次范围；Tab5 partial 只能按明确范围放行。
5. **写动作必须走审批。** 模拟器 flash/session/reset/input/stop、真机 flash/reset/power/repl/camera
   绑定参数哈希；参数变化即需重新审批。
6. **提交是最后一步且不可安全重试。** 提交超时先重查 pending；结果不明转 `SUBMIT_UNKNOWN`，
   绝不自动重复提交。
7. **不调 admin / OTA / 低层命令 / 节点注册心跳 / 事件写入 / 生产配置。**
8. **源 BIN SHA 与 padded firmware SHA 不得混用。** 两者都必须记录。

## 前置配置（由 Broker 提供）

| 变量 | 含义 |
| --- | --- |
| `REVIEW_BROKER_URL` | 本地 Broker 基址 |
| `REVIEW_KIND` | `firmware_version` 或 `project_revision` |
| `REVIEW_POLICY` | 内容规则、执行通道策略、设备白名单、覆盖门槛 |
| `SIM_BASE_URL` | esp-emulator 服务基址（由 Broker 持有） |
| `SIM_TOKEN` | esp-emulator Bearer token（可选，Broker 注入） |

## 流程

### A. 发现与内容/静态审查

1. `review.list_pending(kind)` → 取待审条目（分页）。
2. `review.claim(kind, object_id)` → 保存 `leaseId` / 一次性 `token` / `expiresAt`。
3. **L0 内容审查**：解析 `firmwareDescription` / `versionDescription` 的 Markdown JSON；
   检查暴力/色情/违法/引流、字段完整性、deviceCodes/文件名/描述一致性。
   命中违规 → `passed=false`，**不进入执行**。
4. **L1/L2 静态检查**：下载并复算 sha256/size；解析 ESP image、分区表、app descriptor、版本、
   字符串；与 `deviceCodes` / 文件名 / 版本号做一致性比对。

### B. 选择执行通道

5. `lab.list_sim_devices()` → 用 `deviceCodes` / SKU / `device_id` 匹配；
   检查 `creatable`、`features`、`peripheral_status`、`warnings`、覆盖缺口。
6. 若模拟器覆盖足够 → **模拟器通道**；否则 `lab.list_devices()` 匹配真机；
   两者都不可用 → `BLOCKED_NO_EXECUTION`，按策略 fail-closed。

### C. 模拟器通道

7. `lab.upload_sim_artifact(path)` → 记录源 BIN `sha256`/`size`。
8. `lab.compose_sim_firmware(device_id, artifact)` → 记录 padded `firmware_id`/`sha256`。
9. `lab.create_sim_session(firmware_id, ttl)` → 保存 `session_id`、flash transport/verified。
10. `lab.wait_sim_ready(session_id)` → **不能只等 `running`**；使用 `ready` 条件：
    `serial_markers` / `frame_nonblank` / `frame_min_bytes` / `frame_min_nonblack_pixels`。
    判定看响应里的 `ready=true`，不是 `state=running`。
11. `lab.read_sim_serial()` → 增量读取，保存 offset/next_offset 与原始日志。
12. `lab.capture_sim_frame()` → 保存 PNG + sha256 + 宽高 + 时间。
13. `lab.read_sim_qom_list(path)` → 发现 QOM/寄存器属性。
14. `lab.snapshot_sim_qom(path)` → 取 before/after 快照；必要时 `qom/diff`。
15. `lab.snapshot_sim_flash()` → 运行前后各一次；必要时 `flash/diff`。
16. `lab.read_sim_events()` → 读取生命周期事件（字段名是 `event`）。
17. `lab.download_sim_evidence()` → 获取 ZIP + manifest + 文件 SHA-256。
18. 按测试项注入输入、reset、重复采集，执行功能断言。
19. `lab.stop_sim_session(purge=0)` → 先归档；需要清理时再 purge。

### D. 真机通道（模拟器覆盖不足或用户要求）

20. `lab.request_approval(action_type, parameters)` → 等待 `approved`（参数哈希一致）。
21. `lab.acquire_lease(profile, ttl)` → 保存 lease/token。
22. `lab.upload_artifact(...)` → 测试中心 artifact（X-Sha256 强校验）。
23. `lab.run_task({task_type:"flash_and_smoke_test", checks:[serial_expect(+camera_evidence)]})`。
24. 采集 task/commands/events/serial/camera/measurements。

### E. 证据与提交

25. 功能判定：逐项 `PASS/PARTIAL/FAIL/NOT RUN`；确定 `execution_lane`：
    `SIM_VERIFIED` / `HW_VERIFIED` / `SIM_PARTIAL` / `NOT_RUN` / `FAIL`。
26. 组装证据（见 `references/evidence-schema.json`）→ 生成 `conclusion`（≤1000 字符）。
27. 重查 pending 确认条目仍在且内容未变 → `review.submit(kind, id, passed, conclusion)`。
28. 记录 `beforeStatus/afterStatus`、`replayed`；释放 lease/session；归档。

## 状态机

```
DISCOVERED → CLAIMED → CONTENT_REVIEW → STATIC_CHECKS → EXECUTION_SELECT
  ├─ SIM_ARTIFACT_UPLOADED → SIM_FIRMWARE_COMPOSED → SIM_SESSION_CREATED
  │    → SIM_BOOTING → SIM_APP_READY → SIM_EVIDENCE → SIM_VERIFIED
  └─ APPROVAL_PENDING → LEASED → FLASHING → BOOTING → SERIAL_ASSERT
       → SCREEN_EVIDENCE → FUNCTION_TEST → HW_VERIFIED

SIM_VERIFIED / HW_VERIFIED / SIM_PARTIAL / FAIL / NOT_RUN
→ EVIDENCE_READY → SUBMITTING → DONE

REJECTED_CONTENT | BLOCKED_NO_EXECUTION | QUARANTINED_HASH | SUBMIT_UNKNOWN
```

## 错误分类

| 错误码 | 可重试 | 影响结论 |
| --- | --- | --- |
| `E_DISCOVERY` | 是（退避 ≤3） | 不产生结论 |
| `E_DOWNLOAD` | 是（≤3） | 不产生结论 |
| `E_HASH_MISMATCH` | 否 | `passed=false` + 隔离 |
| `E_NO_DEVICE` | 有限 | 按策略 fail-closed |
| `E_DEVICE_UNAVAILABLE` | 是（换机/换 profile） | 无可用则失败 |
| `E_SIM_UNAVAILABLE` | 是 | 模拟器不可创建 |
| `E_SIM_COVERAGE_GAP` | 否 | `SIM_PARTIAL` 或转真机 |
| `E_SIM_BOOT_TIMEOUT` | 是（≤2） | 失败/转真机 |
| `E_SIM_APP_NOT_READY` | 是（检查 marker/首帧） | 不得判 PASS |
| `E_APPROVAL` | 否（需人工） | 阻塞，不烧录 |
| `E_FLASH` | 是（模拟器重建 session；真机降档 ≤115200） | 失败 |
| `E_SERIAL_EMPTY` | 是（先查就绪/供电） | 无证据 → 失败 |
| `E_ASSERT_TIMEOUT` | 否 | 失败 |
| `E_EVIDENCE_MISSING` | 是（≤2） | 该检查项 `NOT RUN` |
| `E_POLICY_CONTENT` | 否 | `passed=false` |
| `E_SUBMIT` | 有限（5xx 1 次） | 转 `SUBMIT_UNKNOWN` |
| `E_SUBMIT_UNKNOWN` | 否（人工） | 不重复提交 |
| `E_INTERNAL` | 是 | 交恢复流程 |

## 证据目录

见 `docs/DESIGN.md` §5。核心：

```
manifest.json / result.json / content-review.json
static/
simulator/{device-selection,artifact,firmware,session,readiness,serial.log,qemu.*,frames,qom,flash,events,evidence.zip,inputs,assertions}
hardware/        # 真机通道
submission/
agent/
```

必须记录：源 BIN sha256、padded firmware_id、device_id/SKU、session/task ID（脱敏）、
flash transport/verified、serial/frame sha256、QOM 快照、覆盖缺口、时间、错误码、重试次数、
`execution_lane` 和最终结论。

## 日志规范

- 结构化 JSONL：`ts` / `run_id` / `state` / `code` / `detail`。
- token、内网 URL/IP、完整节点/session ID、MAC、序列号不落日志；使用 hash 短标识。
- 时间统一 UTC ISO-8601；frame/serial 同时记录本地采集时间。

## 验收

见 `docs/DESIGN.md` §8。关键：

- 模拟器：`SIM_VERIFIED` 必须满足 profile 匹配 + flash verified + app ready + 功能检查 PASS + 覆盖足够；
- 真机：`HW_VERIFIED` 必须有烧录/启动/功能证据；
- `SIM_PARTIAL` 只有明确范围并经批准才能 `passed=true`；
- 内容违规、hash 不匹配、未执行 → 不得 `passed=true`。

## Smoke test

```bash
# 只读：发现 / 下载校验 / 真机选型
python3 scripts/review_probe.py --pending-only
python3 scripts/review_probe.py --verify-bin --limit 1
python3 scripts/review_probe.py --match-devices

# 模拟器 smoke：创建隔离虚拟 session（不碰真机），结束自动 stop
SIM_BASE_URL="<device-service>" python3 scripts/review_probe.py \
  --sim-smoke --device sticks3 \
  --qom-path /machine/bmi270 --qom-property accel-x
```

模拟器 smoke 的判据：`flash.verified=true`、`ready=true`、serial 可读、frame PNG 可读、
evidence ZIP 可下载、session 停止成功。

## 当前实测限制

- `ready=true` 可能早于 `state=running`；判定以 `ready` 和证据为准。
- `events[]` 的字段是 `event`，不是 `type`。
- `artifact_sha256`（源 BIN）与 `firmware_id`（padded flash）必须分开记录。
- 已实现 evidence/analysis/QOM/flash/events/artifact 管理；不再把这些当缺口。
- 仍无网络模拟、session 跨重启、不可信固件隔离和 artifact/firmware 长期 GC。
- Tab5 外设 partial；CardputerZero 不支持。

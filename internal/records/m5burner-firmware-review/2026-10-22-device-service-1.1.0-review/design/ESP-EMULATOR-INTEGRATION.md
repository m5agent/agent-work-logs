# 固件审查 × esp-emulator 集成设计（v0.3）

- 日期：2026-10-22
- 状态：**API 1.1.0 已实测；模拟器执行通道完成 smoke**
- 依据：`GET /api/v1/openapi.yaml`、`GET /api/v1/devices`、`GET /api/peripherals/<device>`、真实隔离虚拟 session
- 机器可读扩展草案：[esp-emulator-api-requests.openapi.yaml](esp-emulator-api-requests.openapi.yaml)
- 说明：本文不含凭据；结论标注“实测 / 文档 / 待确认”。

---

## 1. 结论

1. **模拟器现在是独立放行通道。**
   目标 profile 可创建、固件/芯片匹配、应用真正就绪、所需检查通过，即可给 `SIM_VERIFIED`，
   并提交 `passed=true`。

2. **`running` 仍不是应用就绪。**
   旧行为在 `running` 时只有 ESP-ROM、全黑帧；1.1.0 新增 `ready` 条件后，可以等待
   `serial_markers` / `frame_nonblank` / 最小 PNG 字节 / 最小非黑像素。
   本轮实测 `ready=true` 时 session 仍可能是 `booting`，之后才转 `running`。
   **审查必须检查 `ready` 字段，不能只检查 `state`。**

3. **此前的高优先级缺口已实测修复：**
   应用 readiness、evidence ZIP、静态固件分析、QOM 枚举/快照/diff、flash hash/read/snapshot/diff、
   生命周期事件、artifact 列表/删除、v1 设备目录增强、旧 `/api/*` 鉴权、`Retry-After`、
   OpenAPI 1.1.0（28 path）。

4. **仍然适合“单机、受信、逐任务冷启动”的审查 MVP。**
   网络模拟、session 跨重启、多租户/不可信固件隔离仍未完成；Tab5 外设仍 partial，Core2 仍有
   PSRAM/cache 稳定性 warning。

5. **设备匹配已可机器化：**
   `/api/v1/devices` 现在返回 `sku`、`device_codes`、`firmware_families`、`coverage`。
   Burner 的 `deviceCodes` 仍需一张显式映射表，不能只靠字符串包含判断。

---

## 2. 实测服务现状（API 1.1.0）

### 2.1 服务与设备

- 服务：`m5stack-device-service`，API `1.1.0`。
- 设备：14 台登记，12 台 QEMU-backed ESP32 可创建；Tab5 `partial`；CardputerZero 不支持。
- 设备能力：`flash / serial / screenshot / input / qom`；**所有设备 `network=false`**。
- Tab5：flash/serial/screenshot/input 可用，`qom=false`，外设有明确 warnings。
- Core2：可用，但仍有 PSRAM/cache 稳定性 warning。

### 2.2 OpenAPI 1.1.0（28 path）

新增/增强的重点：

```text
POST /api/v1/firmware/analyze
GET  /api/v1/firmware/{firmware_id}/analysis
GET  /api/v1/artifacts
DELETE /api/v1/artifacts/{artifact_id}
GET  /api/v1/sessions/{session_id}/events
GET  /api/v1/sessions/{session_id}/evidence
GET  /api/v1/sessions/{session_id}/qom/list
POST /api/v1/sessions/{session_id}/qom-snapshot
GET  /api/v1/sessions/{session_id}/qom/diff
GET  /api/v1/sessions/{session_id}/flash
POST /api/v1/sessions/{session_id}/flash-snapshot
GET  /api/v1/sessions/{session_id}/flash/diff
```

`/wait` 支持：

```json
{
  "timeout_seconds": 60,
  "ready": {
    "serial_markers": ["APP_READY"],
    "frame_nonblank": true,
    "frame_min_bytes": 1024,
    "frame_min_nonblack_pixels": 16,
    "require_all": true
  }
}
```

`/evidence` 支持：

```text
?include=manifest,serial,frames,logs,qom,flash
```

### 2.3 本轮 smoke

对象：StickS3 + cached reference UIFlow2。

| 检查 | 结果 |
| --- | --- |
| session 创建 | `202`，初始 `flashing` |
| 烧录 | `transport=esp-emu-esptool` 或 `cache`，`verified=true`，隔离 flash copy |
| readiness | `ready=true`，`ready_reason=["frame_nonblank"]`，`first_frame_at` 有值 |
| readiness 时 state | 实测可为 `booting`，随后转 `running` |
| 串口 | ROM + 后续 I2C 初始化日志 |
| framebuffer | UIFlow2 首帧 PNG，约 17 KB |
| QOM list | `/machine` 返回 30 个属性 |
| QOM snapshot/diff | 两次 snapshot 可创建；diff 返回 `added/removed/changed` |
| flash hash | 8 MiB virtual flash SHA-256 可读 |
| flash snapshot/diff | 两次 snapshot 可创建；diff 返回 `changed_bytes/ranges` |
| events | 返回 `created/flash_prepared/frame_nonblank/application_ready/...` |
| evidence ZIP | 含 `manifest.json`、serial、frames、logs、qom、flash；文件逐一带 SHA-256 |
| artifact 列表/删除 | 上传、列表、删除均 200 |
| 静态分析 | `valid=true`，bootloader/partition table/app images 均通过 |

**重要语义**：`ready=true` 可能早于 `state=running`。审查判定以 `ready` + 证据为准，不以
`running` 为准。

---

## 3. 更新后的审查工作流（v0.3）

```text
① Burner pending 发现 -> claim/lease
② 内容审查（L0）
   -> 违规直接 passed=false，不进入执行
③ 静态固件检查（L1/L2）
   -> sha256/size 双重校验
   -> esp-emulator /firmware/analyze：
      ESP image / chip ID / partition table / app image / app descriptor
   -> deviceCodes / 文件名 / 版本号 / 设备声明一致性
④ 选择执行通道
   ├─ 模拟器：deviceCodes -> device_id/SKU；检查 creatable/features/coverage
   ├─ 真机：测试中心匹配 DUT
   └─ 两者都不可用 -> fail-closed（或按策略挂起）
⑤ 模拟器执行
   upload artifact -> compose firmware -> create session
   -> wait(ready: serial/frame) -> serial/frame/input
   -> qom list + snapshot -> events
   -> flash snapshot (before/after)
   -> evidence ZIP
   -> stop/purge
⑥ 真机通道（覆盖不足或用户要求）
   approval -> lease -> flash task -> serial/camera -> release
⑦ 证据分级
   SIM_VERIFIED / HW_VERIFIED / SIM_PARTIAL / NOT_RUN / FAIL
⑧ 组装证据 -> 提交 passed/conclusion
```

### 3.1 验证等级

| 等级 | 判定条件 | 可否 `passed=true` |
| --- | --- | --- |
| `SIM_VERIFIED` | profile 匹配；flash verified；`ready=true`；所需功能检查 PASS；覆盖足够 | 可以 |
| `HW_VERIFIED` | 真机烧录 + 启动 + 功能证据 PASS | 可以 |
| `SIM_PARTIAL` | 模拟器跑通，但存在必需能力/模型缺口 | 仅当缺口明确移出本次范围并经批准 |
| `NOT_RUN` | 未执行 | 不可以 |
| `FAIL` | 已执行且失败 | 不可以 |

> `SIM_VERIFIED` 必须写明“模拟器验证”，不能写成“真实硬件验证”，也不能外推物理/射频/声学/功耗结论。

### 3.2 模拟器覆盖规则

- `peripheral_status=simulated` 且 `coverage.complete=true`：可按覆盖范围判 PASS。
- `peripheral_status=partial`：只对未涉及缺失能力的检查判 PASS，并记录 `warnings/missing`。
- `network=false`：Wi-Fi/DNS/TCP/局域网相关检查未覆盖；网络类固件转真机或标 `SIM_PARTIAL`。
- Core2 的 cache/PSRAM warning 必须记录，不能因一次仿真 PASS 认为稳定。

---

## 4. API 映射（审查工具）

| 审查工具 | esp-emulator API | 关键约束 |
| --- | --- | --- |
| `lab.list_sim_devices()` | `GET /api/v1/devices` | 检查 `sku/device_codes/coverage/features` |
| `lab.upload_sim_artifact(path)` | `POST /api/v1/artifacts` | 记录源 BIN `artifact_id`/sha256 |
| `lab.analyze_sim_firmware(firmware_id)` | `POST /firmware/analyze` | 记录 chip/partition/app 分析 |
| `lab.compose_sim_firmware(...)` | `POST /api/v1/firmware` | 记录 padded `firmware_id` 与 `source.artifact_id` |
| `lab.create_sim_session(firmware_id, ready)` | `POST /api/v1/sessions` | 202 异步；容量 429 + Retry-After |
| `lab.wait_sim_ready(id, ready)` | `POST /api/v1/sessions/{id}/wait` | 用 `ready` 字段，不只看 state |
| `lab.read_sim_serial()` | `GET /sessions/{id}/serial` | 记录 offset/next_offset |
| `lab.capture_sim_frame()` | `GET /sessions/{id}/frame.png` | 记录 sha256/宽高/时间 |
| `lab.read_sim_qom_list(path)` | `GET /sessions/{id}/qom/list` | 先用 list 发现属性 |
| `lab.snapshot_sim_qom(path)` | `POST /sessions/{id}/qom-snapshot` | 保存 before/after |
| `lab.diff_sim_qom(before,after)` | `GET /sessions/{id}/qom/diff` | 记录 added/removed/changed |
| `lab.snapshot_sim_flash()` | `POST /sessions/{id}/flash-snapshot` | 运行前后各一次 |
| `lab.diff_sim_flash(before,after)` | `GET /sessions/{id}/flash/diff` | 记录 changed_bytes/ranges |
| `lab.read_sim_events()` | `GET /sessions/{id}/events` | 事件字段是 `event`，不是 `type` |
| `lab.download_sim_evidence()` | `GET /sessions/{id}/evidence` | ZIP + `manifest.json` + 文件 SHA-256 |
| `lab.stop_sim_session()` | `DELETE /sessions/{id}` | 先落证据，再 purge |

---

## 5. 证据结构（v0.3）

```text
evidence/
├── manifest.json
├── result.json
├── content-review.json
├── static/
│   ├── firmware.sha256
│   ├── declared.json
│   ├── esp_image_header.json
│   ├── partition_table.json
│   └── app_descriptor.json
├── simulator/
│   ├── device-selection.json       # deviceCodes -> device_id/SKU -> coverage
│   ├── artifact.json               # 源 BIN sha256/size
│   ├── firmware.json               # padded firmware_id/sha256
│   ├── session.json                # state/ready/flash/events
│   ├── readiness.json              # ready_reason/first_frame_at
│   ├── serial.log
│   ├── frames/current.png + frames.json
│   ├── qom/snapshot-before.json, snapshot-after.json, diff.json
│   ├── flash/snapshot-before.json, snapshot-after.json, diff.json
│   ├── evidence.zip + evidence.sha256
│   └── assertions.json
├── hardware/                       # 真机通道（可选）
├── submission/
└── agent/
```

`result.json` 新增/明确：

```jsonc
{
  "execution_lane": "SIM_VERIFIED",
  "simulator": {
    "device_id": "sticks3",
    "sku": "K150",
    "artifact_sha256": "<source BIN sha>",
    "firmware_id": "<padded flash sha>",
    "ready": true,
    "ready_reason": ["frame_nonblank"],
    "first_frame_at": "…",
    "flash": {"transport": "esp-emu-esptool", "verified": true},
    "evidence_zip_sha256": "…",
    "coverage": {"peripheral_status": "simulated", "complete": true}
  }
}
```

---

## 6. 仍然需要 esp-emulator 优化的能力

### P0

1. **网络模拟与证据**：当前所有设备 `network=false`。网络类固件必须真机，或等待隔离
   user-mode/TAP、DNS/TCP/UDP/pcap。
2. **持久化 job/session**：session 不跨服务重启；需要有持久化 job 状态和幂等恢复。
3. **不可信固件隔离**：当前是受信单机 MVP；多租户/恶意固件需要 VM/容器/资源配额/网络隔离。
4. **Tab5 外设补齐**：摄像头、音频、USB Host、SDIO、动态 I2C/触摸仍 partial。
5. **Core2 cache panic**：已知间歇性启动 panic；重试通过不算修复。

### P1

1. Session `ready` 的 frame metrics 目前主要出现在事件/evidence 中；建议 `wait` 响应直接返回
   `frame_bytes/frame_nonblack_pixels`。
2. `Firmware` 响应目前未直接回 `artifact_sha256`（可用 `source.artifact_id`）；建议显式补齐，
   避免调用方混淆源 BIN 与 padded flash。
3. 继续完善 `/api/peripheral-interfaces` 的 model→interface 一致性测试（本轮已知串线已修复）。
4. Artifact/firmware 的长期 GC、引用计数和保留策略。
5. 多设备并发调度、warm pool、跨主机 worker。

### P2

- UART/I2C/SPI/GPIO/DMA/中断/寄存器访问 trace；
- 确定性时间/时钟注入；
- 重启/掉电/watchdog；
- 文件系统提取与内容 diff；
- 多设备网络拓扑/honeypot；
- 反分析/长时间运行/资源上限。

---

## 7. 已核对的行为与边界

1. `ready=true` 可以先于 `state=running`；审查用 `ready`，不用 `running`。
2. `events[]` 使用 `event` 字段，不是 `type`。
3. evidence ZIP 的 `manifest.json` 包含 session 时间线、device warnings、每个文件的 SHA-256。
4. `artifact_sha256` 是源 BIN；`firmware_id` 是补齐到 flash 后的 SHA，两者不能混用。
5. 旧 `/api/devices`、`/api/peripherals` 等目录接口已纳入鉴权；当前服务未配置 token 时仍可匿名读取，
   LAN 部署必须配置 token 或限制来源。
6. `429` 容量错误带 `Retry-After: 2`。
7. 模拟器证据只证明虚拟执行，不是真机 PASS。

---

## 8. 可执行 smoke

```bash
# 只读目录
curl -sS <device-service-base>/api/v1/health
curl -sS <device-service-base>/api/v1/devices/sticks3

# 创建 + readiness
curl -sS -H 'Content-Type: application/json' \
  -d '{"device_id":"sticks3","ttl_seconds":180,"ready":{"frame_nonblank":true,"frame_min_bytes":1024,"frame_min_nonblack_pixels":16,"require_all":true}}' \
  <device-service-base>/api/v1/sessions

curl -sS -H 'Content-Type: application/json' \
  -d '{"timeout_seconds":60,"ready":{"frame_nonblank":true,"frame_min_bytes":1024,"frame_min_nonblack_pixels":16,"require_all":true}}' \
  <device-service-base>/api/v1/sessions/<id>/wait

# 证据
curl -sS \
  '<device-service-base>/api/v1/sessions/<id>/evidence?include=manifest,serial,frames,logs,qom' \
  -o /tmp/m5-evidence.zip

# QOM / flash / events
curl -sS '<device-service-base>/api/v1/sessions/<id>/qom/list?path=/machine'
curl -sS -H 'Content-Type: application/json' -d '{}' \
  <device-service-base>/api/v1/sessions/<id>/flash-snapshot
curl -sS <device-service-base>/api/v1/sessions/<id>/events
```

本轮实测：readiness、evidence ZIP、QOM list/snapshot/diff、flash hash/snapshot/diff、events、
artifact list/delete、静态分析均成功。

## 9. 待确认

1. `deviceCodes` 是否就是 SKU / `device_id`；需要双方给出映射样例。
2. `SIM_PARTIAL` 是否允许对“不涉及缺失能力”的固件放行；建议允许，但必须在 conclusion 写明范围。
3. 网络类固件在 network lane 完成前必须真机，还是允许 `SIM_PARTIAL`。
4. 多会话/多机 review worker 的调度和持久化方案。

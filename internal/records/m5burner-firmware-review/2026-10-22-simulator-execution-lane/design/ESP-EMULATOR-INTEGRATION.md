# 固件审查 × esp-emulator 集成设计（v0.2）

- 日期：2026-10-22
- 状态：**API 已实测；审查工作流已改为「模拟器或真机」双执行通道**
- 依据：`esp-emulator` 本机部署服务 `GET /api/v1/openapi.yaml`、`GET /api/v1/devices`、`GET /api/peripherals/<device>`、真实 session smoke
- 机器可读变更片段：[esp-emulator-api-requests.openapi.yaml](esp-emulator-api-requests.openapi.yaml)
- 说明：本文不含凭据；所有结论均标注“实测 / 文档 / 待确认”。

---

## 1. 结论

1. **模拟器现在可以成为独立的放行通道，而不是只能给真机做前置。**
   只要目标设备 profile 可创建、固件与 profile 匹配、烧录后应用真正就绪、所需功能检查通过，
   就可以给出 `SIM_VERIFIED` 并提交 `passed=true`。

2. **`session.state=running` 不等于应用就绪。**
   实测 StickS3 + reference UIFlow2：create 后 `running` 时串口只有 ESP-ROM，截图为全黑；
   约 8 秒后才出现 UIFlow2 首帧。审查必须等待 `serial marker` 或 `非空 framebuffer`，
   不能拿 `running` 当 PASS。

3. **模拟器能提供比真机更多的可观测性，但当前 API 只暴露了其中一部分。**
   已有串口、QEMU 日志、PNG framebuffer、输入、QOM 单点读写、reset、TTL session；
   但还缺**应用就绪条件、QOM/寄存器枚举与快照、flash 前后 diff、网络证据、统一 evidence bundle、
   持久化 session/job**。

4. **当前服务适合“单机、受信、逐任务冷启动”的审查 MVP，不适合直接作为多租户/不可信固件沙箱。**
   服务文档明确：网络模拟 disabled、session 内存态、无跨重启恢复、无 untrusted 隔离。

5. **设备匹配已比之前好：Burner 侧新增 `deviceCodes`，仿真器侧有 `device_id` / SKU。**
   但 `/api/v1/devices` 还没返回 `sku`，且 `deviceCodes` 的语义需要双方确认；建议服务端显式暴露
   `sku`、`device_codes`、`firmware_families` 和 `coverage`。

---

## 2. 实测服务现状（2026-10-22）

### 2.1 服务与设备

- 服务：`m5stack-device-service`，API v1.0.0，本机 `<device-service-base>` 在线。
- 设备：14 台登记，12 台 QEMU-backed ESP32 可创建；Tab5 为 `partial`；CardputerZero 不支持。
- 设备能力：`flash / serial / screenshot / input / qom`；**所有设备 `network=false`**。
- Tab5：flash/serial/screenshot/input 可用，`qom=false`，外设有明确 warnings。
- Core2：可用，但仍有 PSRAM/cache 稳定性 warning。

### 2.2 实际 API（OpenAPI 18 条 path）

```text
GET  /api/v1/health
GET  /api/v1/devices
GET  /api/v1/devices/{device_id}
GET  /api/v1/capacity
POST /api/v1/artifacts
GET  /api/v1/artifacts/{artifact_id}
POST /api/v1/firmware
GET  /api/v1/firmware/{firmware_id}
GET  /api/v1/sessions
POST /api/v1/sessions
GET  /api/v1/sessions/{session_id}
DELETE /api/v1/sessions/{session_id}
POST /api/v1/sessions/{session_id}/wait
GET  /api/v1/sessions/{session_id}/serial
GET  /api/v1/sessions/{session_id}/logs
GET  /api/v1/sessions/{session_id}/frame.png
POST /api/v1/sessions/{session_id}/input
POST/GET /api/v1/sessions/{session_id}/qom
POST /api/v1/sessions/{session_id}/reset
POST /api/v1/sessions/{session_id}/renew
```

另有未纳入 `/api/v1` OpenAPI 的目录接口：

```text
GET /api/devices
GET /api/peripherals/<device>
GET /api/peripheral-interfaces
GET /api/devices/<group>/<device>
```

### 2.3 Smoke 结果（StickS3 reference UIFlow2）

| 观察 | 结果 |
| --- | --- |
| 创建 session | `202`，初始 `flashing` |
| 烧录 | `flash.transport=esp-emu-esptool`，`verified=true`，`session_isolated_copy=true` |
| `wait` 无 marker | 返回 `running` |
| running 时串口 | 仅 ESP-ROM/bootloader，约 225 bytes |
| running 时截图 | 全黑 PNG，约 174 bytes |
| 8 秒后串口 | 出现 `E (780) i2c.master: ...` |
| 8 秒后截图 | UIFlow2 首帧，约 17 KB |
| QOM 读取 | `GET /qom?path=/machine/bmi270&property=accel-x` → `{"return":0}` |
| QOM 枚举 | 不提供；不带 property 返回 400 `invalid_qom` |

结论：**必须新增“应用就绪”判定；`ready_marker` 只能解决串口标记这一类条件。**

---

## 3. 更新后的审查工作流（v0.2）

```text
① Burner pending 发现
   -> claim/lease
② 内容审查（L0）
   -> 违规直接 passed=false，不进入执行
③ 静态固件检查（L1/L2）
   -> sha256/size 双重校验
   -> ESP image / partition / app descriptor / strings / deviceCodes 一致性
④ 选择执行通道
   ├─ 模拟器：deviceCodes -> device_id/SKU；检查 supported/creatable/coverage
   ├─ 真机：测试中心匹配 DUT
   └─ 两者都不可用 -> fail-closed（或按策略挂起）
⑤ 模拟器执行
   upload artifact -> compose firmware -> create session
   -> wait(serial marker / frame ready) -> serial/frame/input/qom
   -> 功能断言 -> stop/purge
   （或真机：lease -> approval -> flash task -> serial/camera/evidence）
⑥ 证据分层判定
   -> SIM_VERIFIED / HW_VERIFIED / SIM_PARTIAL / NOT_RUN
⑦ 组装 evidence + conclusion（≤1000 字符，当前 API 已放宽）
⑧ 幂等提交 + 记录 before/afterStatus
```

### 3.1 执行通道选择规则

| 条件 | 选择 |
| --- | --- |
| `device_id` 在模拟器 `creatable=true`，所需 `features` 全为 true，`peripheral_status=simulated` | **优先模拟器** |
| 模拟器 `partial`，但缺失能力不属于本次必需检查 | 模拟器 + 明确 `SIM_PARTIAL` 边界 |
| 模拟器缺少本次必需能力（如网络、Tab5 摄像头/音频） | 真机；无真机则不能 `passed=true` |
| 模拟器不支持或 firmware profile 不匹配 | 真机；无真机则 `BLOCKED` |
| 用户明确要求真机 | 真机 |

### 3.2 验证等级

| 等级 | 含义 | 是否可 `passed=true` |
| --- | --- | --- |
| `SIM_VERIFIED` | 模拟器 target profile 匹配；烧录 verified；应用就绪；所需检查全部 PASS；模型覆盖足够 | **可以** |
| `HW_VERIFIED` | 真机烧录 + 启动 + 功能证据通过 | **可以** |
| `SIM_PARTIAL` | 模拟器跑通，但缺失某项必需能力/模型 | 仅当该缺失项被明确移出本次范围并经批准 |
| `NOT_RUN` | 没有执行 | 不可以 |
| `FAIL` | 已执行且失败 | 不可以 |

> `SIM_VERIFIED` 必须写清“仿真验证”，不能写成“真实硬件验证”。
> 对外文档可以使用“执行验证通过（模拟器）”，但不能声称物理/射频/声学/功耗验证。

---

## 4. 与现有审查 Skill 的 API 映射

| 审查工具 | esp-emulator API | 关键约束 |
| --- | --- | --- |
| `lab.list_devices()` | `GET /api/v1/devices` | 需补 `sku`/`device_codes`/`coverage` |
| `lab.get_device(id)` | `GET /api/v1/devices/{id}` | 检查 `supported/creatable/features/warnings` |
| `lab.upload_artifact(path)` | `POST /api/v1/artifacts` | content-addressed；返回 sha256/size |
| `lab.compose_firmware(device, artifact)` | `POST /api/v1/firmware` | 返回 padded `firmware_id`，**不等于**源 BIN sha |
| `lab.create_session(device, firmware)` | `POST /api/v1/sessions` | 202 异步；TTL；容量 429 |
| `lab.wait_ready(marker)` | `POST /sessions/{id}/wait` | 只有串口 marker；建议新增 frame/readiness |
| `lab.read_serial()` | `GET /sessions/{id}/serial?offset=` | 文本 UTF-8；原始文件应另存 |
| `lab.capture_frame()` | `GET /sessions/{id}/frame.png` | 当前帧；建议加 timestamp/sha |
| `lab.inject_input()` | `POST /sessions/{id}/input` | key/touch/longpress/drag |
| `lab.read_qom()` | `GET /sessions/{id}/qom` | 只支持已知 path/property |
| `lab.reset()` | `POST /sessions/{id}/reset` | 重置 guest，不等于新租约 |
| `lab.stop(purge)` | `DELETE /sessions/{id}?purge=` | `purge=1` 删除证据目录 |
| `lab.list_peripherals()` | `GET /api/peripherals/{device}` | 不在 v1 OpenAPI；若 LAN 暴露需鉴权 |
| `lab.interfaces()` | `GET /api/peripheral-interfaces` | 当前模型映射存在疑似串线，见 §6 |

---

## 5. 证据结构（在 v0.1 基础上新增）

```text
evidence/
├── manifest.json
├── result.json
├── static/
├── content-review.json
├── simulator/
│   ├── device-selection.json       # deviceCodes -> device_id/SKU -> coverage
│   ├── artifact.json               # 源 BIN sha256/size
│   ├── firmware.json               # padded firmware_id/sha256/header_magic
│   ├── session.json                # session_id（脱敏）、state、flash.transport/verified
│   ├── serial.log                  # 原始串口
│   ├── qemu.stdout / qemu.stderr
│   ├── frames/
│   │   ├── frame-001.png           # 每帧记录 sha256/width/height/captured_at
│   │   └── frames.json
│   ├── qom/
│   │   ├── snapshot-before.json
│   │   ├── snapshot-after.json
│   │   └── diff.json
│   ├── inputs.json
│   └── assertions.json
├── hardware/                       # 真机通道（可选）
├── submission/
└── agent/
```

`result.json` 新增：

```jsonc
{
  "execution_lane": "SIM_VERIFIED",   // SIM_VERIFIED|HW_VERIFIED|SIM_PARTIAL|NOT_RUN|FAIL
  "simulator": {
    "device_id": "sticks3",
    "sku": "K150",
    "firmware_id": "<padded flash sha>",
    "artifact_sha256": "<source bin sha>",
    "session_id_hash": "<redacted>",
    "flash": {"transport": "esp-emu-esptool", "verified": true},
    "coverage": {"peripheral_status": "simulated", "missing": []},
    "serial_sha256": "...",
    "frame_sha256": ["..."],
    "qom_snapshots": ["..."]
  }
}
```

---

## 6. 需要 esp-emulator 优化的 API / 服务

### P0（不做会影响审查正确性）

#### E1. 应用就绪条件（不是进程 running）

现状：`wait` 无 marker 时只等到 `running`；实测此时应用尚未启动。

建议：

```jsonc
POST /api/v1/sessions/{id}/wait
{
  "timeout_seconds": 60,
  "ready": {
    "serial_markers": ["UIFLOW_READY", "APP_READY"],
    "frame_nonblank": true,
    "frame_min_bytes": 1024,
    "require_all": true
  }
}
```

返回 `ready_reason`、`first_frame_at`、`first_serial_at`、`serial_marker`。

#### E2. 统一 evidence bundle

现状：只有分散的 serial/log/frame；没有一次性导出。

建议：

```text
GET /api/v1/sessions/{id}/evidence?include=manifest,serial,frames,qom,logs
-> application/zip 或 JSON manifest + 文件列表
```

manifest 至少包含 session、firmware、flash、serial/frame 的 sha256、模型覆盖、时间戳。

#### E3. 静态固件检查 / 兼容性校验

现状：`POST /firmware` 只做大小和 `header_magic`，不解析 partition/app/chip；`device_id` 由调用方声明。

建议：

```text
POST /api/v1/firmware/analyze
-> { chip, flash_size, images[], partition_table, app_descriptor,
     header_magic, valid, errors[], warnings[] }
```

或 `GET /firmware/{id}/analysis`。
至少拒绝：chip 不匹配、没有 partition table、app 地址越界、segments 重叠、app-only 被当作 merged。

#### E4. QOM/寄存器发现与快照

现状：只能读已知 `path+property`；无枚举、无批量快照。

建议：

```text
GET  /api/v1/sessions/{id}/qom/list?path=/machine
GET  /api/v1/sessions/{id}/qom/snapshot?path=/machine&depth=3
GET  /api/v1/sessions/{id}/qom/diff?before=<id>&after=<id>
```

并把 `/api/peripheral-interfaces` 的 path/property 作为可信输入。

#### E5. Flash 读取与前后 diff

现状：`virtual-flash.bin` 存在 session 目录，但没有下载/哈希/diff API。

建议：

```text
GET /api/v1/sessions/{id}/flash?format=bin|sha256
GET /api/v1/sessions/{id}/flash/diff?before=...
```

支持 NVS/分区/文件系统 diff 摘要。

#### E6. 持久化 session/job + 幂等

现状：session 在内存，服务重启丢失；没有 job 级幂等键。

建议：

- `POST /api/v1/jobs`（`Idempotency-Key`）封装 upload→firmware→session→wait→evidence；
- 持久化 job/session 状态；
- `GET /jobs/{id}` 可恢复；
- `cancel` 明确当前 QEMU 是否已停止。

#### E7. 网络模拟与证据（网络类固件必需）

现状：所有设备 `network=false`；网络计划尚未接入。

建议至少提供：

```text
POST /sessions/{id}/network       # 隔离 user-mode / tap
GET  /sessions/{id}/network/evidence
```

证据包含 DNS、TCP/UDP 目标、字节数、时间、pcall/pcap 引用；不得默认把 guest 接入生产 LAN。

#### E8. 目录接口鉴权

现状：`/api/v1/*` 可加 Bearer token，但 `/api/devices`、`/api/peripherals`、`/api/peripheral-interfaces`
不在 `/api/v1`，即使设置 `M5_SERVICE_API_TOKEN` 仍匿名可读。若服务仅监听本机回环 可接受；
一旦 LAN 部署，必须加鉴权或统一收进 `/api/v1`。

---

### P1（影响自动化效率/可运维性）

#### E9. `deviceCodes`/SKU/coverage 进入 v1 device schema

`GET /api/v1/devices` 增加：

```jsonc
{
  "device_id": "sticks3",
  "sku": "K150",
  "device_codes": ["K150"],
  "firmware_families": ["uiflow1", "uiflow2", "esp-idf", "arduino", "micropython"],
  "coverage": {"peripheral_status": "simulated", "missing": []}
}
```

#### E10. 真实 artifact/firmware 列表与清理

- `GET /api/v1/artifacts` 当前是空 stub；
- 增加真实 list、`DELETE`/TTL GC，避免 8–32MB artifact 永久堆积；
- 删除前检查是否被 active session 引用。

#### E11. session 事件时间线

```text
GET /api/v1/sessions/{id}/events
```

包含 `created/flash_start/flash_done/boot_start/first_serial/first_frame/ready/reset/stop` 与时间戳。

#### E12. 队列与重试语义

当前容量满返回 `429`，没有队列。建议 `Retry-After`，或提供 `POST /jobs` 排队与取消。

#### E13. OpenAPI 对齐

- 文档漏掉 `POST /sessions/{id}/stop`（实现有）；
- `InputRequest` 为空 schema；
- `Capacity` 为空 schema；
- `GET /artifacts` 未声明；
- session `firmware_id`/`artifact_sha256` 语义需写清；
- 目录接口未纳入 OpenAPI。

---

### P2（提升审查深度）

- 统一 trace：UART/I2C/SPI/GPIO/DMA/中断/寄存器访问的时间线；
- 确定性时间/时钟注入；
- 重启、掉电、异常恢复、watchdog 场景；
- 文件系统提取与内容 diff；
- 反分析/长时间运行/资源上限；
- 多设备网络拓扑（AP/STA、DNS sinkhole、honeypot）。

---

## 7. 已发现的接口质量问题

1. **`/api/peripheral-interfaces` 的模型映射疑似串线。**
   实测 `gpio-button` 的 `interfaces` 中出现 `/machine/bmi270` 的 `accel-x/gyro-*`，
   这不是按钮接口。`runtime_interfaces.py:build_interfaces()` 看起来把同一 case 的**所有**接口
   复制给了该 case 覆盖的每个 model。审查 Agent 若照此注入 QOM，可能操作错误外设。
   建议：按 model 过滤接口，或在响应中显式给 `model_id -> interfaces` 并加一致性测试。

2. **`running` 被误用为 ready。**
   smoke 已证明它只代表 QEMU/QMP 活着；必须在文档和响应中明确 `running != application ready`。

3. **源 BIN SHA 与 padded firmware SHA 容易混淆。**
   `POST /firmware` 返回的是补齐到 flash 大小后的 `sha256`，不是上传 BIN 的 sha。
   请同时返回 `source_artifact_sha256` 和 `virtual_flash_sha256`；审查证据两者都要保存。

4. **`wait` 的 `ready_marker` 只匹配串口。**
   对只有屏幕输出、没有串口标记的固件无效；需要 `frame_nonblank`/`first_frame` 条件。

---

## 8. 最小 smoke test（当前可执行）

```bash
# 1. 服务与设备
curl -sS <device-service-base>/api/v1/health
curl -sS <device-service-base>/api/v1/devices

# 2. 用 reference 固件创建 StickS3 session
curl -sS -H 'Content-Type: application/json' \
  -d '{"device_id":"sticks3","ttl_seconds":180}' \
  <device-service-base>/api/v1/sessions

# 3. 等 running（注意：这不是应用就绪）
curl -sS -H 'Content-Type: application/json' \
  -d '{"timeout_seconds":60}' \
  <device-service-base>/api/v1/sessions/<id>/wait

# 4. 读串口/画面
curl -sS '<device-service-base>/api/v1/sessions/<id>/serial?offset=0&limit=65536'
curl -sS '<device-service-base>/api/v1/sessions/<id>/frame.png' -o /tmp/frame.png

# 5. 读 QOM 单点
curl -sS '<device-service-base>/api/v1/sessions/<id>/qom?path=/machine/bmi270&property=accel-x'

# 6. 停止
curl -sS -X DELETE '<device-service-base>/api/v1/sessions/<id>?purge=1'
```

本次实测：上述流程成功；`running` 时串口只有 ROM、画面全黑，约 8 秒后出现 UIFlow2 首帧。

---

## 9. 待确认

1. `deviceCodes` 的取值是否就是 SKU / `device_id`；双方需给出映射样例。
2. `peripheral_status=partial` 的 Tab5 是否可对“只涉及显示/触摸”的固件放行（建议可以，但必须标注范围）。
3. 网络类固件在 simulator 网络未完成前，是否允许 `SIM_PARTIAL` 或必须真机。
4. 是否允许审查 Agent 读取 `/api/peripherals`（当前未纳入 v1 鉴权）。
5. 多会话/多机 review worker 的调度和持久化方案。

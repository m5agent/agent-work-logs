# 固件审查接入 esp-emulator：模拟器执行通道报告

## 1. 背景与目标

用户要求将固件审查的执行门槛从“必须真机”改为“**模拟器或真机**”。只要在模拟器上完成
烧录、启动和所需功能检查，即可作为放行依据；模拟器无法覆盖的能力再转真机。

本报告完成三件事：

1. 核对 esp-emulator 的真实 API、设备能力与限制；
2. 用 StickS3 reference 固件跑一次隔离虚拟 session smoke；
3. 更新审查工作流、Skill、证据结构与服务端对接建议。

## 2. 真实 API 核对

服务：`m5stack-device-service` v1.0.0，本机部署。OpenAPI 18 条 path。

已实现：

- 设备目录与单设备 profile；
- content-addressed artifact；
- merged/segmented firmware 组合；
- 按 TTL 的独占 session；
- 虚拟烧录 + prepared-flash cache；
- serial / logs / frame.png / input / QOM / reset / stop；
- 可选 Bearer token。

能力范围：

- 14 台设备登记，12 台 QEMU-backed ESP32 可创建；
- Tab5 可创建但外设 `partial`；
- CardputerZero 不支持；
- 所有设备 `features.network=false`。

## 3. Smoke 结果

对象：StickS3，cached reference UIFlow2。

| 检查 | 结果 |
| --- | --- |
| session 创建 | HTTP 202，初始 `flashing` |
| 烧录 | `transport=esp-emu-esptool`，`verified=true`，隔离 flash copy |
| `wait` 无 marker | 返回 `running` |
| running 时串口 | 仅 ESP-ROM/bootloader，约 225 B |
| running 时画面 | 全黑 PNG，174 B，sha256 `613777…c5c0` |
| 约 8 秒后串口 | 出现 I2C 初始化错误日志 |
| 约 8 秒后画面 | UIFlow2 首帧，17,389 B，sha256 `a75f61…b7e1` |
| QOM 读取 | `/machine/bmi270 accel-x` → 0 |
| 停止 | DELETE session 成功 |

**结论：`running` 只表示 QEMU/QMP 活着，不代表应用就绪。** 审查流程必须增加
“串口 marker / 非空首帧 / 显式 ready 条件”。

## 4. 工作流更新

```text
内容审查 -> 静态检查 -> 选择模拟器或真机
  -> 模拟器：artifact -> firmware -> session -> 应用就绪
     -> serial/frame/QOM/input -> 功能断言 -> stop
  -> 真机：approval -> lease -> flash task -> serial/camera -> release
  -> 证据分级：SIM_VERIFIED / HW_VERIFIED / SIM_PARTIAL / NOT_RUN / FAIL
  -> 提交
```

`SIM_VERIFIED` 可 `passed=true`；`SIM_PARTIAL` 仅在缺失能力被明确移出本次范围并经批准时放行；
两者都不可用则 fail-closed。

## 5. 需要 esp-emulator 优化的能力

### P0

1. **应用就绪条件**：`wait` 支持 `serial_markers`、`frame_nonblank`、`first_frame`，返回
   `ready_reason/first_serial_at/first_frame_at`。
2. **统一 evidence bundle**：`GET /sessions/{id}/evidence`，包含 serial/frame/QOM/log/flash 的
   sha256 与时间线。
3. **静态固件分析**：`POST /firmware/analyze` 或 `GET /firmware/{id}/analysis`，校验 chip、
   partition table、app descriptor、segment 地址与 eFuse/镜像兼容性。
4. **QOM/寄存器发现与快照**：`qom/list`、`qom/snapshot`、`qom/diff`；修复
   `/api/peripheral-interfaces` 中 model 到 interface 的串线问题。
5. **flash 读取与前后 diff**：下载 virtual flash、哈希、NVS/文件系统差异。
6. **持久化 job/session + 幂等**：服务重启可恢复，支持 `Idempotency-Key`。
7. **网络模拟与证据**：隔离 user-mode/TAP、DNS/TCP/UDP/pcap，当前 `network=false`。
8. **目录接口鉴权**：`/api/peripherals`、`/api/peripheral-interfaces` 不在 v1 Bearer 范围内；
   LAN 部署时必须统一鉴权或仅监听本机回环。

### P1

- `GET /api/v1/devices` 补 `sku` / `device_codes` / `firmware_families` / `coverage`；
- `GET /api/v1/artifacts` 当前是空 stub，需真实 list 与 delete/GC；
- session 事件时间线；
- 容量满时 `Retry-After` 或 job 队列；
- OpenAPI 补齐 `stop`、`InputRequest`、`Capacity`、artifact list；
- 明确 `artifact_sha256`（源 BIN）与 `firmware_id`（padded flash）语义。

### P2

- UART/I2C/SPI/GPIO/DMA/中断/寄存器访问 trace；
- 确定性时间/时钟注入；
- 重启/掉电/watchdog；
- 文件系统提取与 diff；
- 多设备网络拓扑/honeypot。

## 6. 证据边界

- 本轮只使用 cached reference UIFlow2，没有用待审固件执行；
- 没有真实硬件烧录/复位；
- 没有网络模拟；
- QOM 只验证单点读取，没有批量快照；
- 所有结论均为模拟器 smoke，不等同于硬件 PASS。

## 7. 交付物

- `design/ESP-EMULATOR-INTEGRATION.md`：完整集成设计与 API 请求；
- `design/DESIGN.md`：更新后的审查总设计 v0.2；
- `skill/firmware-review-agent/`：更新后的 Skill（含 `--sim-smoke` 探针）；
- `evidence/`：running 黑帧、8 秒后 UI 帧、串口摘要。

## 8. 当日待审队列与执行通道映射（只读快照）

2026-10-22 待审接口恢复后，只读拉取到：

- 固件版本：7 条
  - StickS3：2 条（`deviceCodes=STICKS3`，可映射到模拟器 `sticks3`）
  - CoreS3：2 条（`deviceCodes=M5STACK_CORES3`，可映射到模拟器 `cores3`）
  - Air Quality：3 条（`deviceCodes=AIR_QUALITY`，当前模拟器设备目录无对应 profile）
- 资料修订：4 条（VERSION 3 条、PROJECT 1 条）

这说明：

1. `deviceCodes -> device_id` 需要一张显式映射表（`STICKS3 -> sticks3`、`M5STACK_CORES3 -> cores3` 等），
   不能只靠字符串包含判断。
2. Air Quality 类条目当前不能走模拟器，需真机或新增设备 profile。
3. 队列中仍有同一 BIN 挂不同设备、文件名与声明设备不一致的情况，静态一致性检查必须继续保留。

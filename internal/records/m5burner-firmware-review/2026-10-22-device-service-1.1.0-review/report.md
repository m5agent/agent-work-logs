# esp-emulator Device Service 1.1.0 审查工作流验证报告

## 1. 目标

确认 esp-emulator 1.1.0 的修复是否真的可被固件审查工作流使用，并把工作流从
“模拟器只能启动/抓帧”升级为“可完成 readiness、静态分析、证据包、QOM/寄存器快照、
flash 差异和生命周期审计”。

本轮只使用隔离虚拟 StickS3 session，不接触真实硬件，不提交审核结论。

## 2. 实测结果

API：`m5stack-device-service` 1.1.0，OpenAPI 28 path。

### 2.1 设备目录

`GET /api/v1/devices/sticks3` 返回：

- `sku=K150`
- `device_codes=["1897200000000001693"]`
- `firmware_families=["uiflow2","generic-flash"]`
- `coverage={"peripheral_status":"simulated","complete":true}`
- `features={flash:true,serial:true,screenshot:true,input:true,qom:true,network:false}`

### 2.2 应用 readiness

创建 session 时带：

```json
{
  "ready": {
    "frame_nonblank": true,
    "frame_min_bytes": 1024,
    "frame_min_nonblack_pixels": 16,
    "require_all": true
  }
}
```

实测 `wait` 返回：

- `ready=true`
- `ready_reason=["frame_nonblank"]`
- `first_frame_at` 有值
- **`state` 仍为 `booting`**

因此审查判定必须以 `ready` 字段和证据为准，不能等待/依赖 `state=running`。

### 2.3 Evidence bundle

`GET /sessions/{id}/evidence?include=manifest,serial,frames,logs,qom,flash` 返回 ZIP，包含：

- `serial.log`
- `serial1.log`
- `qemu.stdout`
- `qemu.stderr`
- `frames/current.png`
- `qom/snapshot.json`
- `flash/virtual-flash.bin`
- `manifest.json`

manifest 包含 session 时间线、device warnings、每个文件的 size/SHA-256、frame metrics、
QOM 与 flash 摘要。实测 ZIP 约 3.5 MiB，SHA-256 已记录在 `evidence/smoke-summary.json`。

### 2.4 静态固件分析

用 cached reference UIFlow2 上传 artifact，组合成 sticks3 merged flash 后调用
`POST /firmware/analyze`：

- `valid=true`
- chip `esp32s3`
- bootloader 3 segments，image valid
- partition table valid，包含 nvs/phy_init/factory/sys/vfs 5 个分区
- app images valid

说明静态分析已经能承担“镜像/芯片/分区/app descriptor”检查。

### 2.5 QOM 与 flash

- `GET /qom/list?path=/machine` 返回 30 个属性；
- `POST /qom-snapshot` 可生成递归快照；
- `GET /qom/diff` 返回 `added/removed/changed`；
- `GET /flash?format=sha256` 返回 8 MiB virtual flash SHA-256；
- `POST /flash-snapshot` 可生成快照；
- `GET /flash/diff` 返回 `changed_bytes` 和 `ranges`（本轮两次快照无变化）。

### 2.6 事件与 artifact

- `GET /sessions/{id}/events` 返回 `created/state/flash_prepared/frame_nonblank/application_ready/...`；
  注意字段名是 `event`，不是 `type`。
- artifact 上传、列表、删除均成功。

## 3. 工作流更新

新增模拟器执行证据链：

```text
artifact（源 BIN SHA）
-> firmware（padded flash SHA）
-> session（isolated flash）
-> wait(ready)
-> serial/frame
-> qom list/snapshot/diff
-> flash hash/snapshot/diff
-> events
-> evidence ZIP
-> stop
```

`SIM_VERIFIED` 条件：

1. 目标 device profile 匹配，`creatable=true`，所需 features 为 true；
2. `flash.verified=true`，session flash 为隔离副本；
3. `ready=true`，且 readiness 依据符合本次固件；
4. 所需功能检查 PASS；
5. QOM/flash/事件证据已归档；
6. 模型缺口为空，或缺口已明确移出本次范围。

`SIM_PARTIAL` 只能在缺口被明确批准后放行；网络类固件目前仍需真机或等待网络 lane。

## 4. 仍存在的缺口

| 缺口 | 影响 | 处理 |
| --- | --- | --- |
| `network=false` | Wi-Fi/DNS/TCP/局域网行为无法仿真 | 转真机，或标 `SIM_PARTIAL` |
| session 不跨重启 | Agent 崩溃后不能恢复同一 QEMU 进程 | Broker 记录 job/证据，必要时重建 |
| 无不可信固件隔离 | 不能把未知固件直接跑在多租户主机 | 单机受信/专用 worker；后续 VM/容器隔离 |
| Tab5 partial | 摄像头/音频/USB/SDIO/动态 I2C 不足 | 只对已覆盖能力放行，其他转真机 |
| Core2 cache/PSRAM warning | 一次仿真 PASS 不代表稳定 | 记录 warning，不宣称稳定性修复 |
| `Firmware` 响应未直接带 artifact_sha256 | 源 BIN 与 padded flash 易混淆 | 使用 `source.artifact_id`，并在证据中并列记录 |

## 5. 结论

1.1.0 已满足当前审查 MVP 的核心模拟器执行需求。下一步可以把待审 StickS3/CoreS3 条目接入
模拟器 lane；Air Quality 由于没有对应 profile，仍需真机或新增设备模型。

模拟器证据只证明虚拟执行，不是真机验证；对外结论必须保留这一边界。

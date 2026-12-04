# Basic v2.7 合并镜像的会话固件身份与证据 ZIP 校验

## 背景与现象

固件审查任务 `job-8569d1ce85e5`（lane `SIM_PARTIAL`）以 `manual_review` / `E_SIM_EVIDENCE_INCOMPLETE` 收口，结论为“请核对虚拟设备证据归档”。需要判断这次失败是否属于模拟器（esp-emulator / QEMU 模型）问题。

固件为 AD Arcade for M5Stack v1.10.1，BIN `AD-Arcade-M5StackCore-v1.10.1.bin`（1,323,696 B，SHA-256 `d3072172ab1b7edbcebf367cc640655167dcb74f272e4dd1720ba3c22c87c53e`），目标机型 Core Series / Basic v2.7（K001-V27，ESP32-D0WDQ6-V3）。审查结论已提交 Burner（afterStatus=PENDING）。

## 取证与假设

初始假设有三类：QEMU 断言或模型缺失、启动竞态、证据收集/绑定失败。

证据直接排除了前两类：

- 串口完成 ROM 启动并打印 `[AD Arcade] v1.10.1 board=1 (M5Stack) imu=0 pwrIsC=1` 与 NVS 行；
- 60.237 s 观察窗口内 13 次采样，帧哈希逐次变化，`reset_count=0`、`panic_count=0`；
- `boot_and_ui`、`virtual_observation`、`guest_health`、`stop_state` 均为 PASS；
- 失败 gate 是 `evidence_archive`，其状态为 `NOT VERIFIED` / `missing_invalid_or_incomplete_evidence_zip`。

进一步发现同一 BIN 在系统里有三个 SHA：

| 身份 | SHA-256 | 大小 |
| --- | --- | --- |
| 上传 artifact（源 BIN） | `d3072172ab1b7edbcebf367cc640655167dcb74f272e4dd1720ba3c22c87c53e` | 1,323,696 B |
| `/firmware` 合成镜像（merged） | `f64cf197579fe030af6a903fd2d5b633a620c9e4ed26abf7fbd188cb606a6065` | 4,194,304 B |
| 实际 16 MiB 虚拟 flash | `ed294a1a97ad687096b05d37307d0881bd6e4f66461370e43661cbc644b7f408` | 16,777,216 B |

三者的关系是纯填充：`pad4 = sha256(raw + 0xFF × (4 MiB − len))`，`pad16` 同理。会话记录 `firmware_id=f64cf197…`，但 `firmware_sha256=d3072172…`、`artifact_sha256=d3072172…`；证据 manifest 的 `session.firmware_sha256` 也是 `d3072172…`。

## 根因

`basic-v27` 的 legacy profile flash 是 4 MiB（`tests/uiflow2/device_matrix.json` 的 `0x400000`），而 esp32sim 原生 board 是 16 MiB。`platform/tools/device_service.py:14690-14696`（origin/main `61ff6e05d`）使用：

```python
if use_esp32sim and native_board.flash != spec.flash_size:
    # Merged uploads are stored at the legacy Flash size. Use the
    # immutable upload for a smaller board and validate it below.
    if firmware and firmware.get("kind") == "merged" and firmware_source.get("artifact_id"):
        firmware_sha = firmware_source["artifact_id"]
        firmware_path = self.artifacts.path(firmware_sha)
    spec = replace(spec, flash_size=native_board.flash)
```

注释声明该覆盖只针对“更小的 board”，但条件用了 `!=`。本机型原生 flash（16 MiB）大于 legacy profile（4 MiB），分支仍命中，于是：

1. 会话改用源 BIN 作为 `firmware_sha`，`/firmware` 记录仍是 4 MiB 合成镜像；
2. 审查侧用 `/firmware.sha256` 校验证据 ZIP 的 `manifest.session.firmware_sha256`，身份不匹配 → `NOT VERIFIED`；
3. 同一差异使 crash receipt 被判为 `receipt_identity_or_schema_mismatch`，crash 诊断退化为不可 symbolized。

该分支由 `ea67a72949ddc7719010fdb544394fc5feb4c809`（2026-11-27）引入，自 `61ff6e05d` 仍在 origin/main 上。

## 影响面

- 对 `basic-v27` 的 merged 上传是确定性的：每次审查都会出现双身份并落到 `E_SIM_EVIDENCE_INCOMPLETE` / manual_review，且 crash symbolization 不可用。
- 其他机型目前没有出现：本地 job 存档中 430 条同时可解析 `/firmware` 合成 SHA 与会话 SHA 的记录（18 个机型），仅本机型出现 `session == source artifact`，其余均等于 `/firmware.sha256`。
- 会话实际启动与显示正常，因此这是证据绑定/身份契约缺陷，不是 QEMU 模型、断言或启动竞态问题。

## 复现与验证

离线复算三种 SHA：

```sh
python3 - <<'PY'
import hashlib
raw = open('AD-Arcade-M5StackCore-v1.10.1.bin', 'rb').read()
print('artifact', hashlib.sha256(raw).hexdigest())
for mib in (4, 16):
    data = raw + b'\xff' * (mib * 1024 * 1024 - len(raw))
    print(f'pad{mib}', hashlib.sha256(data).hexdigest())
PY
```

证据 ZIP 的两种校验期望值：

```text
validate_bundle(..., firmware_sha256=f64cf197…) -> NOT VERIFIED (missing_invalid_or_incomplete_evidence_zip)
validate_bundle(..., firmware_sha256=d3072172…) -> PASS (10 members)
```

ZIP 成员大小与 SHA-256 全部与 manifest 吻合，说明归档本身没有缺失或损坏，差异只来自身份期望值。

## 期望行为与修复建议

- `/sessions/{id}` 的 `firmware_id`/`firmware_sha256` 应与创建它的 `/firmware` 记录一致；实际烧录字节摘要已由 flash 记录单独给出（本例如 `ed294a1a…`），无需覆盖 firmware 身份。
- merged 上传改用不可变 artifact 的覆盖只应在“原生 board 更小”时触发（`native_board.flash < spec.flash_size`）；`basic-v27`（16 MiB > 4 MiB）应保留合成镜像身份。
- 若保留源 BIN 作为烧录输入，可把“烧录来源”与“firmware 身份”解耦，避免会话/manifest 与 `/firmware` 不一致。

## 证据等级与边界

- virtual-device validation：同一 BIN 在 `m5stack-basic-v27` 上启动、60.237 s 运行、13 次采样、帧持续变化、0 reset / 0 panic。
- code-level verification：分支条件与注释意图不符；三种 SHA 的填充关系可离线复算；证据 ZIP 的 `NOT VERIFIED` → `PASS` 差集由期望值切换复现。
- NOT RUN：物理 Core Basic 复现；修复后的新会话重跑；输入/功能声明探针（本轮 0 输入）；QEMU 模型断言（本轮无断言）。
- 本记录不声称任何电气、声学或 RF 行为，也不把虚拟结果表述为物理测量。

## 风险与回滚

本记录未修改模拟器代码，无回滚动作。修复该身份契约后应重跑本 job，确认证据归档 gate 转为 PASS，并检查后续 UI/OCR 与声明覆盖 gate；修复只影响会话身份字段时，flash 内容与启动行为应保持不变。

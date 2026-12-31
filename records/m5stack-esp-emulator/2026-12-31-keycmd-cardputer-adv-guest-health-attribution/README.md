# KeyCmd 1.0.0（Cardputer-Adv）模拟器启动失败归因

- 日期：`2026-12-31`
- 结果：`REVIEW`（只读归因完成；非模拟器缺陷，未开 issue、未评论、未改代码、未 push 模拟器仓库）
- 工作类型：`firmware_review_attribution`
- 问题来源：内部固件审查任务 `job-a6cc64201bfb`（lane=`SIM_PARTIAL`、status=`manual_review`、error_code=`E_SIM_GUEST_HEALTH_UNVERIFIED`）
- 源码版本：`m5agent/m5stack-esp-emulator` esp32sim runtime `ae609f38055f7944609a2bb8a48d1eac38beb343`；审查服务 `auto-firmware-review @ ee2d788`
- 环境：macOS arm64；对既有审查任务证据目录做只读归因；Device Service esp32sim（`cardputer-adv`）；未使用真机

## 结论

这次 `manual_review` **不是模拟器（esp-emulator / QEMU 模型）缺陷，也不是固件崩溃**：固件在 74.61 s 观察窗内稳定运行、画面非空（240×135，32400 非黑像素），`boot_and_ui`、`virtual_observation`、`app_liveness` 均为 `PASS`，无 panic、无非法指令、无设备增删，`flash-diff` 无变化。串口与运行时 stderr 共同显示：固件在约 84 s 时按自身逻辑进入 deep sleep，触发 `cause 0x5 (DEEPSLEEP)` 复位（`rst:0x5 (DSLEEP)` 重新启动），随后在 1 秒内恢复到 `[boot] KeyCmd v1.0.0` 并继续输出心跳。

`E_SIM_GUEST_HEALTH_UNVERIFIED` 来自**审查侧来宾健康判据**：`guest_health.reason=guest_reset_after_observation_started`。审查服务 `progress_receipt`（`service/guest_evidence.py:95-145`）在连续采样中发现 `reset_count`/`last_reset_reason` 变化即判 `NOT VERIFIED`，即使复位是固件主动 deep sleep 唤醒这一正常行为、且模拟器如实上报 `DEEPSLEEP` 原因、`app_liveness` 仍为 `PASS`。审查侧未区分“异常崩溃/看门狗复位”与“固件主动 deep sleep 唤醒”。

结论覆盖层级：`virtual-device validation`（74.61 s 运行观察、串口、QOM diff、`guest_progress`、`flash-diff`、`crash-diagnostics`）＋ `review` / `code-level verification`（审查服务 `service/guest_evidence.py:95-145`、`service/app.py:6695-6696` 与运行时 stderr `chip reset ... cause 0x5 (DEEPSLEEP)`）。

## 关键证据

- 固件：`KeyCmd` 1.0.0，Cardputer-Adv（SKU K132-Adv，ESP32-S3FN8），M5Burner 版本 ID
  `2138449841554145282`，BIN `KeyCmd-v1.0.0-factory.bin`，1,839,584 B，SHA-256
  `3114422a79758c4bdc787d6c841a6ad3ddec604c8040973cc58ccc9e1191130c`。
- 归一化 8 MiB 镜像 SHA-256 `6849a2375e2a69c7446ff55c1bad5268f9d8c57b91dfed5dbe0d763df9a23b3c`；
  虚拟烧录后 flash SHA-256 `5b8ddc192135161dbd30371094cff0dedcc969e399929f8ddf234540dd8ebaa3`；
  bootloader、分区表、`factory` 应用均 valid（`arduino-lib-builder` / IDF `v6.1.1-dirty`），
  分区止于 7,405,568 B，未超 8 MiB。
- 运行时：esp32sim commit `ae609f38055f7944609a2bb8a48d1eac38beb343`，binary SHA-256
  `9aa658c4290cd04fd1d4727dd1cf9cdeda9238be757381771f12f415e6d0c12f`，ROM SHA-256
  `c0ce0f338d1de1bdc6efbef1591779a2a42c1ab7d759d3c6ae8ae63a7dd34cfd`，板卡
  `m5stack-cardputer-adv`，8 MiB flash / 0 PSRAM。
- 会话运行：`observation` 74.61 s（要求 60 s），状态 `running`，2 次采样；`frame_nonblank`
  32400 像素；`crash-diagnostics` `panic_count=0`、`repeated_resets=false`、
  `core_dump=not_observed`、`backend_illegal_instruction=false`。
- 复位证据：`qemu.stderr` 记录 `[emu] chip reset at t=87.498s: cause 0x5 (DEEPSLEEP)`；串口在
  `[hb] t=84004` 后出现 `[sleep] 2000 ms -> deep sleep; wake is a deep-sleep reset (M5Launcher bootscreen)`，
  随后为 `rst:0x5 (DSLEEP)` 的 ROM 横幅与应用重建日志；`qom-diff` 无设备增删，`soc/instructions`
  106,070,396 → 976,851,238。
- 查重：`m5agent/m5stack-esp-emulator` 搜索 `guest_reset_after_observation_started`、
  `deep sleep reset guest health`、`cardputer-adv deep sleep`，无同因 issue。

## 文件

- `report.md`：完整归因路径、失败阶段判定、审查侧代码定位与边界
- `run.json`：结构化记录
- `evidence/summary.json`：脱敏后的任务、镜像、运行时、串口、观察、guest_health、QOM diff 与查重摘要
- `evidence/serial-redacted.log`：串口全文（已脱敏内网地址）

## 未覆盖项

- 真机 Cardputer-Adv 与 Openterface KeyMod BLE 配对/HID 透传、WiFi 键盘、SSH、AI Agent 功能：`NOT RUN`。
- 重跑审查服务或修改审查侧健康判据：`NOT RUN`（任务要求只读归因，且不属模拟器仓库改动）。
- 模拟器代码修复与回归：`NOT RUN`（无模拟器缺陷归因）。

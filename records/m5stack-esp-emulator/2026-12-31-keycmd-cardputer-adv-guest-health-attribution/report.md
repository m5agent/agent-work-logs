# KeyCmd 1.0.0（Cardputer-Adv）模拟器启动失败归因报告

## 背景

固件审查任务 `job-a6cc64201bfb`（固件 `KeyCmd` 1.0.0，设备 Cardputer-Adv，M5Burner 版本 ID
`2138449841554145282`，BIN `KeyCmd-v1.0.0-factory.bin`，1,839,584 B，SHA-256
`3114422a79758c4bdc787d6c841a6ad3ddec604c8040973cc58ccc9e1191130c`）结果为
lane=`SIM_PARTIAL`、status=`manual_review`、error_code=`E_SIM_GUEST_HEALTH_UNVERIFIED`，审查结论
“请核对至少 60 秒运行观察和持续来宾进展。”，已提交 Burner（`afterStatus=PENDING`）。目标是判断
本次失败是否落在模拟器（esp-emulator / QEMU 模型）侧，只有在可复现且证据充分时才对模拟器仓库
提 issue。

## 失败阶段定位

1. **镜像与分区解析**：8 MiB 归一化镜像
   `6849a2375e2a69c7446ff55c1bad5268f9d8c57b91dfed5dbe0d763df9a23b3c` 的 bootloader（offset 0）、
   分区表（offset 32768）和 `factory` 应用（offset 65536）均 valid（IDF `v6.1.1-dirty` /
   `arduino-lib-builder`，app version `1088015`），分区止于 7,405,568 B，未超 8 MiB。排除镜像/
   分区解析失败。
2. **虚拟烧录与会话**：`flash_prepared verified=true`、session-isolated copy；归一化镜像为
   `direct-complete-flash-image`，`flash-diff changed_bytes=0`；会话全程 `running`，无会话丢失。
3. **模型/外设缺失与 QEMU 断言**：runtime 为 `esp32sim`（非 QEMU），board
   `m5stack-cardputer-adv`，8 MiB flash / 0 PSRAM；`qemu.stderr` 仅虚拟 AP/网络/ROM/SD/pcap 及
   deep sleep 复位常规行，无 host 断言、illegal instruction 或外设缺失错误。`qom-diff` 无设备
   增删，仅 `panel/frames`、`panel/version`、SD 统计与 SoC 计数变化。排除模型/外设缺失与
   QEMU 断言。
4. **固件崩溃与启动竞态**：`crash-diagnostics` `panic=null`、`panic_count=0`、
   `repeated_resets=false`、`core_dump=not_observed`、`backend_illegal_instruction=false`；串口
   持续输出 `[hb]` 心跳，无回溯、无看门狗报告。排除固件崩溃与启动竞态。
5. **60 秒观察与应用层**：`virtual_observation` `status=PASS`，`elapsed_seconds=74.61`（要求
   60 s），2 次采样均 `running`；`boot_and_ui` `status=PASS`、`ready_reason=["frame_nonblank"]`，
   240×135 画面 32400 非黑像素；`app_liveness` `status=PASS`、`signal=fresh_frame_source_responded`。
   串口显示 `[boot] KeyCmd v1.0.0 (default build)`、`[fb] display 240x135 rot=0`、
   `[scan] start 8000ms`、`[macro] sd mount ok`，并进入 `[hb] st=scan done` 周期心跳。审查结论
   中的 60 s 观察与应用存活条件在证据层面均已满足。
6. **复位根因**：固件在约 84 s 主动进入 deep sleep，串口记录
   `[sleep] 2000 ms -> deep sleep; wake is a deep-sleep reset (M5Launcher bootscreen)`，随后 ROM
   以 `rst:0x5 (DSLEEP)` 启动并重新加载应用；运行时 stderr 同步记录
   `[emu] chip reset at t=87.498s: cause 0x5 (DEEPSLEEP)`。这是固件文档化的睡眠/唤醒行为，
   模拟器如实建模 `DEEPSLEEP` 复位原因，不是模拟器异常复位或固件崩溃。
7. **错误码根因**：`guest_health.status=NOT VERIFIED, reason=guest_reset_after_observation_started`。
   审查服务 `progress_receipt`（`service/guest_evidence.py:95-145`）在相邻采样
   `reset_count`/`last_reset_reason` 变化时直接返回该 reason；`service/app.py:6695-6696` 据此把
   `health_check` 置为 `NOT VERIFIED`。本例三次采样 `reset_count=1`、`last_reset_reason=5`，
   来自固件主动 deep sleep 唤醒，而 `app_liveness` 仍为 `PASS`、`failure_attribution` 四类列表
   均为空。审查侧未区分“异常/看门狗复位”与“固件主动 deep sleep 唤醒”。

## 查重与处置

在 `m5agent/m5stack-esp-emulator` 搜索 `guest_reset_after_observation_started`、
`deep sleep reset guest health`、`cardputer-adv deep sleep`，无匹配 issue。

归因落在审查侧来宾健康判据（未区分固件主动 deep sleep 复位与异常复位），不满足模拟器缺陷
开单条件：**未创建 issue、未补评论、未修改模拟器代码、未 push 模拟器仓库、未关闭任何 issue**。
本次只读归因已归档到工作记录仓库。

## 证据等级

- `virtual-device validation`：74.61 s 运行观察、串口、QOM diff、`guest_progress`、
  `flash-diff`、`crash-diagnostics`、屏幕帧。
- `code-level verification`：审查服务 `auto-firmware-review @ ee2d788` 的
  `service/guest_evidence.py:95-145` 与 `service/app.py:6695-6696` 错误码产生路径。
- 未使用真机，未做 BLE/HID/WiFi/SSH 等射频或协议验证。

## 未覆盖与风险

- 真机 Cardputer-Adv 与 Openterface KeyMod 的 BLE 配对、HID 透传、微动/按键手感、WiFi 键盘、
  SSH 终端与 AI Agent 功能：`NOT RUN`。
- 审查服务健康判据是否应忽略固件主动 deep sleep 唤醒（`last_reset_reason=5` / DSLEEP）或
  在复位后延续观察，需人工确认并在审查服务侧修复（不属模拟器仓库改动）。
- 未重跑审查任务、未修改模拟器模型或出回归结果。

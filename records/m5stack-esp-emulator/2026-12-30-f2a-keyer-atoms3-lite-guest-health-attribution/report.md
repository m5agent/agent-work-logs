# F2A Keyer Link 1.09（AtomS3-Lite）模拟器启动失败归因报告

## 背景

固件审查任务 `job-f48e5d1cd5b4`（固件 `F2A Keyer Link` 1.09，设备 AtomS3-Lite，M5Burner 版本 ID
`2138059751244337153`，BIN `F2A_Keyer_Link_v1.09.bin`，749,888 B，SHA-256
`5f9e37fc2ef2ebf1d47f32c92dd73300e8efdd199045987b5ac8d8d54319f8bf`）结果为
lane=`SIM_PARTIAL`、status=`manual_review`、error_code=`E_SIM_GUEST_HEALTH_UNVERIFIED`，审查结论
“请核对至少 60 秒运行观察和持续来宾进展。”，已提交 Burner（`afterStatus=PENDING`）。目标是判断
本次失败是否落在模拟器（esp-emulator / QEMU 模型）侧，只有在可复现且证据充分时才对模拟器仓库
提 issue。

## 失败阶段定位

1. **镜像与分区解析**：8 MiB 归一化镜像
   `d690d29e7d8b0223db6e94d4092cb79dcf2d8f7530fb23d5588f633a5f65ae53` 的 bootloader（offset 0，
   entry `0x403c88ac`）、分区表（offset 32768）和 `app0` 均 valid（IDF
   `v5.3.2-174-g083aad99cf-dirty` / `arduino-lib-builder`，app version `c1053bc`），`app1` 为空，
   分区止于 8 MiB；SPIFFS 是空的 `UNFORMATTED` 分区。排除镜像/分区解析失败。
2. **虚拟烧录与会话**：`flash_prepared` verified、session-isolated copy；会话
   `1c1743c42e6948a2bc4904dc3ff05782` 全程 `running`，`flash-diff` `changed_bytes=0`，无复位、
   无会话丢失。
3. **模型/外设缺失与 QEMU 断言**：runtime 为 `esp32sim`（非 QEMU），commit
   `3266dad3a5a506ff530ff2752d913a9bff5560ca`，board `m5stack-atoms3-lite`，8 MiB flash / 0 PSRAM；
   运行期 stderr 仅虚拟 AP/网络/ROM/pcap/脚本注入常规行，无 host 断言、illegal instruction 或设备
   节点缺失导致的中断。固件自述“REQUIRES the F2A Keyer Link board. An ATOM S3 Lite alone will not
   work.”属专用基板的硬件前提，需人工复核其功能声明，但不是本次 `E_SIM_GUEST_HEALTH_UNVERIFIED`
   的产生原因。
4. **固件崩溃与启动竞态**：`crash-diagnostics` `status=no_evidence`，`panic_count=0`、
   `reset_count=0`、`reboot_requests=0`、core dump `not_observed`、`backend_illegal_instruction=false`；
   串口 556 B 仅含 ROM 横幅与 bootloader 载入行，停在 `entry 0x403c88ac`，无应用串口日志，也无
   重启或异常回溯。排除固件自身崩溃。
5. **60 秒观察与持续来宾进展**：`virtual_observation` `status=PASS`，`elapsed_seconds=60.098`，
   14 次采样全部 `running`；`guest_health.samples` 中 core 0 retired 指令
   `1,987,309,942` → `2,017,872,530` → `2,045,268,429`，`virtual_time_ns`
   `75,500,562,916` → `76,660,574,116` → `77,700,582,650`，`reset_count=0`，满足审查服务
   `progress_receipt` 的持续进展判据（`service/guest_evidence.py:95-145`）。这意味着审查结论里的
   “核对至少 60 秒运行观察和持续来宾进展”两项在证据层面均已满足。
6. **应用层活动**：QOM diff 显示板载 RGB LED 由 `[[0,0,0]]` 变为 `[[40,0,40]]`，
   `board/leds/updates` 与 `onboard_io/led-frames` 由 5 增至 250，`onboard_io/led-rgb` 0 →
   2621480；`soc/instructions` 50,603,680 → 1,986,978,872、`soc/cycle` 273,602,180 →
   14,947,306,300。固件应用已启动并在 60 s 内持续驱动 LED，非死机或卡在启动。
7. **错误码根因**：`guest_health.status=NOT VERIFIED, reason=cpu_progress_only`。审查服务在
   `service/app.py:6662-6678` 对无屏设备调用 `app_liveness_receipt(..., display=false)`；该函数
   （`service/guest_evidence.py:147-161`）在 `display=false` 时只把“最终三次采样串口均有新行”
   （`serial_output_continued`）视作应用存活信号。本固件由镜像字符串 `MIDI+CDC` 可见走 USB
   MIDI/CDC、不使用串口日志，最终三次采样 `serial_lines=0`，于是 `app_liveness` 为
   `NOT VERIFIED`、`signal=null`，`app.py:6677` 将已 PASS 的 guest progress 降级为
   `NOT VERIFIED / cpu_progress_only`。审查侧没有把 QOM 中可见的 `led-frames`/LED 状态变化作为
   无屏设备的应用存活证据。`failure_attribution` 四类列表均为空。

## 查重与处置

在 `m5agent/m5stack-esp-emulator` 搜索 `cpu_progress_only`、`guest health`、`app liveness`、
`E_SIM_GUEST_HEALTH_UNVERIFIED`、`AtomS3-Lite`、`atoms3-lite LED`、`serial silent`、
`displayless`、`LED frames`：仅命中已关闭的 #496（FakeOBD 1.0.0，classic ESP32 BLE 初始化在无
`--ble/ELF` 时卡死，串口停在 Wi-Fi 行且 RGB frames=0），与本例“无崩溃、程序持续运行并驱动 LED、
仅审查侧缺串口/画面应用存活信号”的症状和根因不同，不构成重复。

归因落在审查侧来宾健康判据（无屏设备仅接受串口输出了解应用存活，未使用已有 QOM LED 活动），
不满足模拟器缺陷开单条件：**未创建 issue、未补评论、未修改模拟器代码、未 push 模拟器仓库、
未关闭任何 issue**。本次只读归因已归档到工作记录仓库。

## 证据等级

- `virtual-device validation`：60.098 s 运行观察、串口、`device_state`/`guest_progress`、QOM diff、
  `flash-diff`、`crash-diagnostics`。
- `code-level verification`：审查服务 `auto-firmware-review @ ee2d788` 的
  `service/app.py:6662-6678` 与 `service/guest_evidence.py:95-171` 错误码产生路径。
- 未使用真机，未做真实射频/音频/电键验证。

## 未覆盖与风险

- 真实 AtomS3-Lite 与专用 F2A Keyer Link 基板的启动、按键/电键、USB MIDI/麦克风音频、PTT 与
  电台交互：`NOT RUN`（基板未上市，固件自述单独 AtomS3-Lite 不可用）。
- 审查服务健康判据是否应把 QOM LED 活动/`led-frames` 纳入无屏设备应用存活信号，需人工确认并
  在审查服务侧修复（不属模拟器仓库改动）。
- 未重跑审查任务、未修改模拟器模型或出回归结果。

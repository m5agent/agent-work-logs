# F2A Keyer Link 1.09（AtomS3-Lite）模拟器启动失败归因

- 日期：`2026-12-30`
- 结果：`REVIEW`（只读归因完成；非模拟器缺陷，未开 issue、未评论、未改代码、未 push 模拟器仓库）
- 工作类型：`firmware_review_attribution`
- 问题来源：内部固件审查任务 `job-f48e5d1cd5b4`（lane=`SIM_PARTIAL`、status=`manual_review`、error_code=`E_SIM_GUEST_HEALTH_UNVERIFIED`）
- 源码版本：`m5agent/m5stack-esp-emulator @ 3266dad3a5a506ff530ff2752d913a9bff5560ca`（esp32sim runtime）；审查服务 `auto-firmware-review @ ee2d788`
- 环境：macOS arm64；对既有审查任务证据目录做只读归因；Device Service esp32sim（`atoms3-lite`）；未使用真机

## 结论

这次 `manual_review` **不是模拟器（esp-emulator / QEMU 模型）缺陷，也不是固件崩溃**：虚拟设备在 60.098 s 观察窗内持续运行，镜像/分区解析正常，无 panic、无复位、无设备增删，QOM 中板载 RGB LED 持续更新（`led-frames` 5 → 250，颜色 `[0,0,0]` → `[40,0,40]`），说明固件应用层已在运行并驱动 LED。

`E_SIM_GUEST_HEALTH_UNVERIFIED` 来自**审查侧来宾健康判据**：`guest_progress` 核心 0 退休指令持续增长且满足持续进展判据，但 AtomS3-Lite 无屏（`display=false`），审查服务的 `app_liveness_receipt` 只接受“最终三次采样串口都有新行”作为应用存活信号；本固件走 `MIDI+CDC`、串口无应用日志（556 B 停在 ROM 载入/`entry 0x403c88ac`），于是 `app_liveness` 为 `NOT VERIFIED`，`guest_health` 被降级为 `NOT VERIFIED` / `cpu_progress_only`。审查侧未把 QOM 的 LED 帧/状态变化作为无屏设备的应用存活证据。

结论覆盖层级：`virtual-device validation`（60 s 运行、串口、QOM diff、device_state/guest_progress、flash diff）＋ `review` / `code-level verification`（审查服务 `service/app.py:6662-6678`、`service/guest_evidence.py:95-171`）。

## 关键证据

- 固件：`F2A Keyer Link` 1.09，AtomS3-Lite（SKU C124，ESP32-S3FN8），M5Burner 版本 ID
  `2138059751244337153`，BIN `F2A_Keyer_Link_v1.09.bin`，749,888 B，SHA-256
  `5f9e37fc2ef2ebf1d47f32c92dd73300e8efdd199045987b5ac8d8d54319f8bf`。
- 归一化 8 MiB flash 镜像 SHA-256
  `d690d29e7d8b0223db6e94d4092cb79dcf2d8f7530fb23d5588f633a5f65ae53`；bootloader、分区表、
  `app0` 均 valid（IDF v5.3.2-174-g083aad99cf-dirty / arduino-lib-builder），`app1` 为空，
  分区表恰好覆盖 8 MiB；SPIFFS 为空的 `UNFORMATTED` 分区，未阻塞启动。
- 运行时：esp32sim commit `3266dad3a5a506ff530ff2752d913a9bff5560ca`，binary SHA-256
  `c4517222f758498ed5740b31dc1eb6f8cb77d05b122b5cf1ecdef7a716c70e1f`，ROM SHA-256
  `c0ce0f338d1de1bdc6efbef1591779a2a42c1ab7d759d3c6ae8ae63a7dd34cfd`，board
  `m5stack-atoms3-lite`，8 MiB flash / 0 PSRAM。
- 会话 `1c1743c42e6948a2bc4904dc3ff05782`：状态 `running`，观察 60.098 s、14 次采样；串口
  556 B（UART0 与 USB-Serial-JTAG 各 278 B 合并），仅 ROM/引导段，停在 `entry 0x403c88ac`，
  无 panic/reset；`flash-diff` `changed_bytes=0`。
- `guest_progress` 三次采样：core 0 retired `1,987,309,942` → `2,017,872,530` →
  `2,045,268,429`，`virtual_time_ns` `75,500,562,916` → `76,660,574,116` → `77,700,582,650`，
  `reset_count=0`（满足持续进展判据）。`app_liveness` 三样本 `serial_lines=0` → `NOT VERIFIED`。
- QOM diff：`board/leds/rgb` `[[0,0,0]]` → `[[40,0,40]]`，`board/leds/updates` 与
  `onboard_io/led-frames` 5 → 250，`onboard_io/led-rgb` 0 → 2621480；`soc/instructions`
  50,603,680 → 1,986,978,872，`soc/cycle` 273,602,180 → 14,947,306,300；无设备增删。
- 镜像字符串含 `F2A Keyer Link`、`MIDI+CDC`、`F2A_Keyer_Link_1.00/src/main.cpp`，与应用走
  USB MIDI/CDC、不使用串口日志的行为一致。
- 查重：`m5agent/m5stack-esp-emulator` 搜索 `cpu_progress_only`、`guest health`、`app liveness`、
  `E_SIM_GUEST_HEALTH_UNVERIFIED`、`AtomS3-Lite`、`atoms3-lite LED`、`serial silent`、
  `displayless`、`LED frames`，仅命中已关闭的 #496（FakeOBD 1.0.0，classic ESP32 BLE 初始化卡死，
  串口停在 Wi-Fi 行且 RGB frames=0），症状与根因不同；无同因 issue。

## 文件

- `report.md`：完整归因路径、失败阶段判定、审查侧代码定位与边界
- `run.json`：结构化记录
- `evidence/summary.json`：脱敏后的任务、镜像、运行时、串口、观察、guest_health、QOM diff 与查重摘要
- `evidence/serial.log`：串口全文（556 B）
- `patches/`：不适用（未改模拟器代码）
- `code/`：不适用（无新增可重建工程）

## 未覆盖项

- 真机 AtomS3-Lite 及专用 F2A Keyer Link 基板复验：`NOT RUN`（基板未上市，固件自述 AtomS3-Lite 单独不可用）。
- F2A 电键、USB MIDI/麦克风音频、PTT、真实电台交互：`NOT RUN`。
- 重跑审查服务或修改审查侧健康判据：`NOT RUN`（任务要求只读归因，且不属模拟器仓库改动）。
- 模拟器代码修复与回归：`NOT RUN`（无模拟器缺陷归因）。

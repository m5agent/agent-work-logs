# 视觉主机接入第 1-2 批：AtomS3U + Atom VoiceS3R

- 日期：`2026-11-02`
- 目标仓库：`m5agent/m5stack-esp-emulator`
- 层：内部（含本地路径与构建细节）
- PR：[#80](https://github.com/m5agent/m5stack-esp-emulator/pull/80)
- 结果等级：`virtual-device PASS`（限定路径）；`hardware NOT RUN`

## 目标

仓库 38 款视觉主机中 14 款只有外壳、没有运行登记。本批把其中两款接入为独立原生 QEMU 主机，并保持“视觉/候选/通过”分层。

## 结论

| 设备 | machine | 官方固件 | 同 guest 结果 |
| --- | --- | --- | --- |
| AtomS3U (K125) | `m5atoms3u` | UIFlow2 v2.5.4 `2099000000000000005`，SHA-256 `7b874293…` | `BOARD 138`、`RGB 0x204060`、`led-frames=4`、`rmt0 tx-completions=4/96 symbols/0 errors`、GPIO41 按键到达 guest |
| Atom VoiceS3R (C126-ECHO) | `m5atomvoices3r` | UIFlow2 v2.5.4 `1897200000000000775`，SHA-256 `9348083a…` | `BOARD 145`、`SPEAKER_RUNNING 1`、`STATUS ok`、I2S1 TX DMA 捕获 53,248 B 非静音 PCM（SHA-256 `7dccc526…`） |

## 关键证据

- `docs/evidence/2026-11-02-atoms3u-host/{README.md,summary.json}`
- `docs/evidence/2026-11-02-atom-echos3r-host/{README.md,summary.json}`
- 两条设备矩阵 case `PASS`，`run_device_matrix.py --flash-transport direct`
- 平台测试 `1729` 通过（`10` skipped）；四个生成器 check PASS；`check_pr_scope` PASS
- 补丁：`patches/0110-atoms3u-board.patch`、`patches/0111-atom-voices3r-board.patch`

## 环境

- QEMU 源：`espressif/qemu` `40edccac415693c5130f91c01d84176ae6008566`
- 原生层顺序：`scripts/qemu-wasm-build/sources.lock.json`（到 `0109`）+ `0110` + `0111`
- 构建产物 `qemu-system-xtensa` SHA-256 `492e7e809a7600b0dcdbeb46eb8893e2a0958da288366e70d9b12e0efd9f4ffd`
- 工作树：`/Users/m5agent/Documents/ChatGPT/esp-emulator-shellsim`（PR 分支 `m5agent/atoms3u-visual-host`）

## 未覆盖

- AtomS3U：IR GPIO12、SPM1423 PDM 麦克风、Grove Unit、USB CDC、物理光学/声学/电气。
- Atom VoiceS3R：NS4150B 使能 GPIO18、Voice Base IR GPIO47、麦克风、Grove Unit、USB CDC、物理声学。
- 剩余 12 款视觉主机与 150 款仅视觉 Unit 未完成；StickV 为 K210、StickT2 为异构芯片，不使用 ESP32 alias。

## 目录

- `README.md`（本文件）
- `report.md`：完整过程、根因/决策与复现
- `run.json`：机器可读记录
- `patches/`：两个板级补丁（base 为 sources.lock 原生层到 `0109`）

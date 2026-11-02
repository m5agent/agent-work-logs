# 视觉主机第 4 批（Basic v2.7）与 Unit A 类 5 款数据面

- 日期：`2026-11-02`
- 目标仓库：`m5agent/m5stack-esp-emulator`
- 层：内部
- PR：[#84](https://github.com/m5agent/m5stack-esp-emulator/pull/84)（已合入）、[#85](https://github.com/m5agent/m5stack-esp-emulator/pull/85)（已合入）
- 结果等级：virtual-device PASS（限定路径）；Unit A 类为 planned（无 guest 证据前不升级）

## 结论

1. **Basic v2.7 (K001-V27)** 接入为独立 classic ESP32 machine `m5basic`：
   - ILI9342C 320×240、A/B/C GPIO39/38/37、Grove A + IP5306 `0x75` 共享 G21/G22、I2S0 DAC G25、无 PSRAM；
   - 新 `m5.ip5306` 寄存器模型（复位值/reserved 掩码/充电请求/READ0-1-3-4；默认 READ4=0xff **不伪造电量**）；
   - 官方 UIFlow2 v2.5.4-4MB（`1897200000000000786`，sha256 `613a802d…`）同 guest 启动，矩阵 3/3 PASS；
   - QMP 注入 A/B/C 经 panel→GPIO→M5Unified 回读；I2S0 DAC PCM 250,368 B / 31,913 非零；
   - 设备数 27→28，QEMU-backed 25→26。
2. **Unit A 类 5 款**（`ssr`/`earth`/`hall`/`reflective-ir`/`vibrator`）QEMU 控制器数据面落地（0114，只复用既有路径）；catalog 34→39，runtime 全部 `planned`、hosts 为空，服务仍以 `runtime_model_gap` 拒绝，**没有** simulated/PASS 声明。

## 证据

- `docs/evidence/2026-11-02-basic-v27-host/{README.md,summary.json}`
- `patches/0113-basic-v27-board.patch`、`patches/0114-unit-gpio-batch1.patch`
- 平台测试全量 `1729 OK (skipped=10)`；四 check 全绿；两 PR CI 全绿后合入。

## 未覆盖

- Basic：IP5306 电芯/充电/升压电气、KEY 电源键、microSD、背光 PWM、Grove Unit、模拟 DAC/声学、16MB 全片 Flash、stock 菜单/网络、真机。
- Unit：guest/Device Service 证据（下一阶段）、ssr 电气、hall 空间逻辑、earth 阈值、vibrator 电机行为。

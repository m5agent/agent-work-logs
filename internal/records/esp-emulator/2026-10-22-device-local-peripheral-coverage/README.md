# ESP Emulator 设备本机外设覆盖闭环

- 日期：`2026-10-22`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：用户要求所有模拟设备不只完成显示和触摸，还要完整模拟并打通其他外设，且新增设备不能继承别的设备测试结果
- 源码版本：`m5agent/m5stack-esp-emulator @ 24be28cd9eec7c40d4930b4edb8db1466d42f2ef`（原始记录提交 `0f0320ff18e51c80b70ee451c9e7cc9042a30a1c`，前序实现提交 `3117324`，基线 `5209837`）
- 环境：macOS Apple Silicon；Espressif QEMU 9.2.2 worktree；UIFlow2 2.5.3；ESP-IDF v5.5.4；无真机

## 结论

将外设覆盖从“设备有一个测试组”收紧为“设备上的每个 simulated 模型都有本机运行用例”。新增 `case_models` 映射、跨设备本机覆盖校验、Device Center 可读的组件级运行时用例和模型覆盖摘要。

同时修复了审计中发现的真实缺口：

- 外部 RX8130/PCF8563 改由 `machine.I2C` 直接读写 BCD 寄存器并校验走时，不再把只修改 SoC 系统时间的 `machine.RTC` 当成 RTC 芯片证据；
- PaperMono GPIO42 蜂鸣器接入 ESP32-S3 I2S TX/GDMA，主机 PCM 可抓取 1-bit delta-sigma 波形；
- PaperMono/PaperColor 的 QMP `P` 键接入板级电源键；
- 补齐 PaperColor 电源/RTC/按键、PaperMono 电源键与蜂鸣器、Core2 触摸/RTC/电源键用例；
- 修正 AtomS3R 两个测试镜像的 VFS 越界，并增加 flash/VFS 边界 CI 校验。
- 增加 `qom_steps` / `qom_sequence_settle`，在同一个运行中的固件实例里按时间顺序注入多次状态，并让 Device Center 接口暴露带延迟的 `qom-sequence`。
- CoreS3 AXP2101、StamPLC INA226、Nesso N1 BQ27220/AW32001、PaperColor M5PM1 均完成运行中状态跃迁验证，不是重启后单次快照。

原始全量模拟结果：67/67 matrix cases、272/272 checks PASS；平台单元测试 48/48 PASS；14 台设备中 13 台外设闭环，Tab5 仍因原生 P4 后端限制保持 `partial`。

后续源码又加入了运行中外设状态序列、摄像头自动递增帧和 CoreS3 动画/音频示例。
遵循用户“暂停全量测试”的要求，最新配置 **没有重跑 67-case 全量矩阵**；只运行了
7 个受影响 case，结果为 7/7 case、38/38 check PASS。补充平台测试为 49/49 PASS，
`runtime_coverage` 与 `peripheral_catalog` 校验均通过。最新声明配置为 67 个
matrix case、274 个 check，不能把补充定向结果表述为 274/274 全量 PASS。

## 关键证据

- 完整矩阵：`evidence/peripheral-matrix-summary.json`
- 运行中状态跃迁矩阵：`evidence/peripheral-matrix-summary-runtime-transitions.json`
- 最新定向补测：`evidence/peripheral-matrix-summary-targeted-followup.json`
- 最新补测摘要：`evidence/verification-summary-followup.txt`
- 最新平台测试：`evidence/platform-tests-followup.txt`
- 平台测试：`evidence/platform-tests.txt`
- 运行时接口与设备本机模型覆盖：`evidence/runtime-interfaces.json`
- 动态状态接口：`evidence/runtime-interfaces-runtime-transitions.json`
- PaperColor M5PM1 电压跃迁：`evidence/papercolor-m5pm1-transition-summary.json`
- QEMU 增量补丁：`patches/0001-papermono-buzzer-and-power-key.patch`
- 摄像头运行中帧流补丁：`patches/0002-m5-lcd-cam-runtime-frame-seed.patch`
- 失败后定点复测：`evidence/atoms3r-retry-summary.json`

## 未覆盖项

- 未进行任何真实硬件验证；所有 PASS 都只代表 QEMU/模拟后端。
- 最新 67-case、274-check 配置未执行干净全量，当前只有历史 67/272 全量基线和最新 7/38 定向结果。
- Tab5 的动态 I2C、RTC 走时注入、I2S/PCM、MIPI-CSI、USB Host、SDIO、ST7123 寄存器触摸和 IP2326 状态机仍未闭环。
- Core2 仍存在既有的间歇性 flash/cache 跨核启动 panic；本记录只记录测试重试下的通过，不将其视为已修复。

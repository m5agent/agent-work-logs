# M5Unified #463 follow-up: BMI270 motion-interrupt registers and codec power path

- 日期：`2026-12-17`
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Unified/pull/463
- 源码版本：`m5stack/M5Unified` PR head `eeae47081ef1767e0c2fe9ec3504311a25b7dc9d`；`m5stack/M5GFX` develop `fcb8c9705f3dde43584fa2d071e2e93cf5cd801f`
- 环境：本机 Device Service，`sticks3` 的 `esp32sim` 虚拟设备（BMI270 I2C 模型）；Arduino-ESP32 3.3.13，`arduino-cli` 1.6.0

## 结论

对 ainyan03 在 PR #463 新评论中的问题做增量核查：

- **BMI270 寄存器层**：虚拟设备确认 PR 的 `setMotionInterrupt(true)` 后 `INT_MAP_DATA(0x58)` 仍为 `0xFF`，`INT1_IO_CTRL(0x53)` 变为 `0x0A`；`setMotionInterrupt(false)` 只清除 `INT1_MAP_FEAT(0x56)`，`0x53` 仍为 `0x0A`。一个本地变体在使能时清除 `0x58` 低 4 位、禁用时恢复保存的 `0x58`/`0x53`，虚拟设备回读为 `0x58=0xF0, 0x53=0x0A` → `0x58=0xFF, 0x53=0x00`。
- **麦克风**：代码检查确认 PR 在 `Speaker.end()` 且麦克风未运行时切断 PM1 GPIO4 的 codec/麦克风电源，下一次 `Mic.begin()` 是冷启动；与 StopWatch 保留音频电源的做法不同。PaperColor Max 实机录音/静音时长未测。
- **原理图问题**：合并的板型 spec 与 PR 代码都没有声明 GPIO4 外部上拉或 PM1 CHG_EN 到 IP2312U 的连接，无法从仓库确认。

结论覆盖到 virtual-device validation（仅 BMI270 寄存器读写）加 code-level verification；PaperColor Max 的 motion wake、音频与原理图问题均为 NOT RUN。

## 关键证据

- 构建或运行：PR head 与本地变体均用 Arduino-ESP32 3.3.13 构建，并创建 `sticks3` 虚拟设备会话采集串口标记。
- 产物或部署：merged BIN SHA256 见 `evidence/build.txt`；上游 PR 分支未修改。
- 实机或服务执行：
  - PR head：`after_begin 0x58=0xFF 0x53=0x00`；`after_enable 0x58=0xFF 0x53=0x0A 0x56=0x40`；`after_disable 0x58=0xFF 0x53=0x0A 0x56=0x00`。
  - 变体：`after_enable 0x58=0xF0 0x53=0x0A 0x56=0x40`；`after_disable 0x58=0xFF 0x53=0x00 0x56=0x00`。
- 日志、测量或协议：`evidence/serial-pr-head.log`、`evidence/serial-fix-variant.log`。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：串口日志与构建元数据
- `patches/0001-motion-interrupt-fix.diff`：本地建议变体（对 PR head 可应用）
- `code/bmi_probe.ino`：可重建的 BMI270 寄存器探针

## 未覆盖项

- PaperColor Max 硬件：NOT RUN（本机无该板，Device Service 无 `papercolor-max` profile；`papercolor` 是 400×600 ED2208 面板，不是同一目标）。
- motion wake 的实机睡眠/唤醒时长与 GPIO8 是否在静止时脉冲：NOT RUN；BMI270 模型不产生 INT1 边沿。
- PaperColor Max 实机两段录音与每 250 ms 的 max-min：NOT RUN；虚拟设备不建模 ES8311 模拟上电/预热与声学。
- GPIO4 外部上拉与 PM1 CHG_EN/IP2312U 连接：NOT RUN，需要原理图或实测；仓库板型 spec 未记录。

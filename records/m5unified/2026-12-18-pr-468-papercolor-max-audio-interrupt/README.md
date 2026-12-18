# M5Unified #468：PaperColor Max 音频电源与中断唤醒修复复核

- 日期：`2026-12-18`
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Unified/pull/468 （作者 `hlym123`，组织成员）
- 源码版本：`m5stack/M5Unified` base `f1a571ffcd63816153c429d3d3711f63ff7e9334`，PR head `c5d221cb45edd7a6b80dcb9ab5787c91848ede0b`
- 环境：本机 Device Service，`sticks3` 的 `esp32sim` 虚拟设备（BMI270 I2C 模型）；Arduino-ESP32 3.3.13，`arduino-cli` 1.6.0

## 结论

PR #468 是已合并 PR #463 的后续修复，涉及三处行为改动与一处注释更新：

- **BMI270 motion IRQ**：代码审查与虚拟设备验证通过。`setMotionInterrupt(true)` 清除 `INT_MAP_DATA(0x58)` 低 4 位并设置 `INT1_IO_CTRL(0x53)=0x0A`、`INT1_MAP_FEAT(0x56)` bit6；`setMotionInterrupt(false)` 恢复保存的 `0x53`/`0x58`。在 `sticks3` 虚拟设备上，base 使能后 `0x58` 仍为 `0xFF`、禁用后 `0x53` 仍为 `0x0A`；PR head 回读为 `0x58=0xF0, 0x53=0x0A` → 禁用后 `0x58=0xFF, 0x53=0x00`，重复使能/更新参数/禁用均一致。该虚拟设备是共享 `BMI270_Class` 实现路径的替代设备。
- **音频 codec standby**：存在一个代码级回归风险。`papercolormax_codec()` 在禁用麦克风时无条件写入完整 ES8311 standby 序列（`0x0D=0xFC, 0x0E=0x6A, 0x00=0x00`），移除了原先“另一路径仍在运行时不动共享音频电源”的保护；`0x00` 会停止 ES8311 的 CSM/时钟管理，`0x0D=0xFC` 会关闭模拟电源，因此扬声器仍在播放时停止麦克风（或 `Mic.begin()` 失败回收）会中断播放。建议在全 standby 前检查 `Speaker.isRunning()` 或改为只关闭 ADC 方向。
- **GPIO4 RTC pulls**：代码与编译通过；启动时先 `rtc_gpio_deinit` 并关闭 RTC 上下拉，再配置为数字输入。PaperColor Max 上是否消除立即唤醒未实机验证。
- **Power_Class.inl**：仅注释 `IP2312U` → `IP2315` 并删除过时注释，无行为改动。

结论覆盖到 virtual-device validation（仅 `sticks3` 上的 BMI270 寄存器路径）加 code-level verification；PaperColor Max 音频、GPIO4 唤醒与实机行为均为 NOT RUN。PR CI 36/36 SUCCESS。

## 关键证据

- 构建或运行：PR head 与 base 均用 Arduino-ESP32 3.3.13 构建 merged BIN，并在 `sticks3` 虚拟设备采集串口标记；`check_inl_sources.py` 通过。
- 产物或部署：merged BIN SHA256 与构建命令见 `evidence/build.txt`；PR CI 36/36 成功。
- 实机或服务执行：
  - base：`after_enable1 0x58=0xFF 0x53=0x0A 0x56=0x40`；`after_disable1 0x58=0xFF 0x53=0x0A 0x56=0x00`。
  - PR head：`after_enable1 0x58=0xF0 0x53=0x0A 0x56=0x40`；`after_enable2_update 0x58=0xF0 0x53=0x0A`；`after_disable1 0x58=0xFF 0x53=0x00 0x56=0x00`；重复禁用与再次使能/禁用结果一致。
- 日志、测量或协议：`evidence/serial-sticks3-base.txt`、`evidence/serial-sticks3-pr-head.txt`。
- 交付：GitHub 评论（英文，唯一一条）：https://github.com/m5stack/M5Unified/pull/468#issuecomment-7828539496；PR 保持 `OPEN`，未关闭、未 push 代码。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：串口日志与构建元数据
- `patches/0001-pr468.diff`：PR 完整 diff（对 base `f1a571f` `git apply --check` 通过）
- `code/probe468.ino`：可重建的 BMI270 寄存器探针

## 未覆盖项

- `hardware validation`：NOT RUN。本机无 PaperColor Max 实机；音频 rail/codec 上电与 standby、RX8130 GPIO4 唤醒、BMI270 motion wake 时长均未测。
- PaperColor Max 虚拟设备验证：NOT RUN。实时 Device Service 设备列表没有 `papercolor-max` profile；可用的纸类 profile 为 `m5paper`、`papercolor`（400×600 E Ink Spectra 6）、`paperdiy`、`papermono`、`papers3`，其中 `papercolor` 是另一块板卡，不能替代 PaperColor Max。因此音频 codec 与 GPIO4 RTC 路径仅做 code-level verification（加 ESP32-S3 构建通过）。
- BMI270 INT1 边沿/实际唤醒：NOT RUN；`sticks3` 模型只验证寄存器读写，不产生 INT1 边沿。
- PaperColor Max 麦克风预热与录音 PCM：NOT RUN；无实机且 `esp32sim` 不建模 ES8311 模拟预热与声学。

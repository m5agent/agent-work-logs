# M5Unified #463 follow-up 报告

## 背景

- 来源：https://github.com/m5stack/M5Unified/pull/463 新评论（2026-12-17），讨论 PaperColor Max 板级支持的 motion wake、codec 上电后的麦克风以及原理图问题。
- 现象或需求：
  1. `BMI270_Class::begin()` 写 `0xFF` 到 `INT_MAP_DATA(0x58)`，`setMotionInterrupt(true)` 未清除 INT1 的 data-ready 映射，`setMotionInterrupt(false)` 未恢复 `INT1_IO_CTRL(0x53)`。
  2. PR 在麦克风和扬声器都停止时关闭 codec 电源；StopWatch 经验显示冷启动后约 0.5 s 录音接近静音。
  3. 询问 GPIO4 是否有外部上拉、`setBatteryCharge()` 的 PM1 CHG_EN 是否控制 IP2312U。
- 目标：只回答新增问题，不重复首轮评审；给出可执行验证或明确限制。

## 结论

- 状态：PARTIAL（virtual-device validation + code-level verification）。
- 根因或关键判断：
  - PR head 在虚拟 BMI270（`sticks3`）上：`begin()` 后 `0x58=0xFF`、`0x53=0x00`；`setMotionInterrupt(true)` 后 `0x58=0xFF`、`0x53=0x0A`、`0x56=0x40`；`setMotionInterrupt(false)` 后 `0x58=0xFF`、`0x53=0x0A`、`0x56=0x00`。寄存器层证实两个现象。
  - 本地建议变体：使能时 `0x58 &= 0xF0`（保留 INT2 半部）并写 `0x53=0x0A`，禁用时恢复保存的 `0x53` 和 `0x58`；回读为 `0x58=0xF0, 0x53=0x0A, 0x56=0x40` → `0x58=0xFF, 0x53=0x00, 0x56=0x00`。
  - `papercolormax_codec()` 在 `enabled=false` 时，若另一条路径未运行就关闭 PM1 GPIO4；因此 `Speaker.end()` 后紧接 `Mic.begin()` 会经历 codec 冷启动，且只等待 10 ms 后写寄存器。StopWatch 的 speaker 回调明确保留音频电源以避免下一次采集重新预热，PR 路径与它不同。
  - 板型 spec 只把 GPIO4 标为 `dev:rtc.int`，未记录外部上拉；代码在启动时设内部上拉，但 `_powerOff()` 的 ESP32-S3 ext0 路径未额外启用 RTC 域上拉。PM1 CHG_EN 到 IP2312U 的连接在 spec 中未出现，spec 只记录 GPIO18 读取 IP2312U D1 状态。
- 改动范围：未修改上游 PR 分支；仅在临时副本上验证寄存器修复变体。

## 证据

### 代码或配置

- `src/utility/imu/BMI270_Class.inl:64`：`begin()` 写 `INT_MAP_DATA_ADDR = 0xFF`。
- `src/utility/imu/BMI270_Class.inl:94-122`：`setMotionInterrupt()`；使能时只写 `0x53=0x0A` 并置 `0x56` bit6，不写 `0x58`；禁用时只清 `0x56` bit6，不恢复 `0x53`。
- `src/M5Unified.inl:704-745`：`papercolormax_codec()`；关闭路径在另一路径空闲时写 PM1 GPIO4=false，开启路径只延时 10 ms 后写 ES8311。
- `src/M5Unified.inl:817-829`：StopWatch speaker 关闭路径保留 Audio Power，并注明避免下次采集重新预热。
- `src/M5Unified.inl:2063`：GPIO4 `input_pullup`；`src/utility/Power_Class.inl:942-956`：PaperColor Max 启动配置。
- `src/utility/Power_Class.inl:229-230`：PaperColor Max 声明 `cap_set_charge_enable`；`src/utility/Power_Class.inl:4073-4074`：GPIO18 读取 IP2312U D1 状态。

### 执行

- 环境：本机 Device Service，`sticks3` `esp32sim`（board 26，BMI270 I2C 模型）；arduino-cli 1.6.0，esp32:esp32 3.3.13。
- 命令：见 `evidence/build.txt`；探针见 `code/bmi_probe.ino`。
- 结果：
  - PR head：`after_begin int_map_data(0x58)=0xFF int1_io_ctrl(0x53)=0x00`；`after_enable_ok int_map_data=0xFF int1_io_ctrl=0x0A int1_map_feat=0x40`；`after_disable_ok int_map_data=0xFF int1_io_ctrl=0x0A int1_map_feat=0x00`。
  - 变体：`after_enable_ok int_map_data=0xF0 int1_io_ctrl=0x0A int1_map_feat=0x40`；`after_disable_ok int_map_data=0xFF int1_io_ctrl=0x00 int1_map_feat=0x00`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | PR head 与本地变体均编译通过，生成 8 MiB merged BIN |
| transport | PASS | 串口标记 `PROBE DONE` 正常输出，BMI270 寄存器读写生效 |
| device_response | PASS | `0x58`/`0x53`/`0x56` 回读与代码路径一致 |
| data_behavior | PARTIAL | 寄存器位变化验证；无 INT1 边沿/唤醒与音频数据面 |
| visual_or_physical | NOT RUN | 无 PaperColor Max 实机、无 papercolor-max virtual profile |

## 验证边界

- PaperColor Max 的静置 10 s 睡眠/移动唤醒、GPIO8 静止脉冲：NOT RUN；本机 Device Service 实时列表无 `papercolor-max`，`sticks3` 模型不生成 BMI270 INT1 边沿。
- PaperColor Max 两段 3 s 录音与 250 ms max-min：NOT RUN；无该板，`esp32sim` 不建模 ES8311 模拟上电/预热与声学。
- 原理图：GPIO4 外部上拉、PM1 CHG_EN 与 IP2312U 的连接均未在仓库文档记录，需要作者提供原理图网络或实测。

## 风险与回滚

- 未修改上游分支、未关闭 PR、未 push。临时变体仅用于寄存器验证；是否合入由作者决定。

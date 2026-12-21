# M5Unified #473 M5Dial PWM 背光与内部 I2C NACK 报告

## 背景

- 来源：[m5stack/M5Unified#473](https://github.com/m5stack/M5Unified/issues/473)，
  作者 `GOB52`，2026-12-21T10:27:36Z 创建，状态 `OPEN`，无评论，日文正文。
- 现象：M5Dial 在 G9 背光以 PWM 调光时，内部 I2C（SDA G11 / SCL G12）上的 RTC
  `0x51` 与触摸 `0x38` 偶尔返回地址 NACK；立即重试每次成功。亮度 0/255、LCD 睡眠时
  0 次；亮度 64/128 约 2.6–3.5 次/秒；I2C 降至 100 kHz 不降低每秒失败数；把 PWM
  频率从 44.1 kHz 降到 1 kHz 约降至 1/30；同为 44.1 kHz PWM 的 Tab5 内部 I2C 为 0 次。
- 作者补充：M5Dial 原理图中内部 I2C 未见外置上拉（并引用 m5stack/M5Dial#17），推断是
  PWM 开关噪声耦合到内部 I2C；其 M5Unit-RTC 已对失败访问做一次重试。

## 结论

- 状态：`PARTIAL`（virtual-device validation 已执行但无法复现该电气现象；
  code-level verification 完成；hardware validation `NOT RUN`）。
- 关键判断：
  1. 代码上内部 I2C 与背光 PWM 是独立外设/独立引脚：M5Unified `M5Unified.inl:108` 为
     M5Dial 配置 In SCL=G12 / SDA=G11；M5GFX Dial 板级数据
     `esp32s3_board_data.hpp:183-200` 为 `internal_i2c_sda=11`、`internal_i2c_scl=12`、
     `internal_i2c_port=1`、`backlight_gpio=9`；`:798-803` 与
     `esp32s3_construct.inl:231-234,251` 把背光引脚接到 LEDC PWM（44.1 kHz、ch7），
     `Light_PWM.inl:68-87` 以 9 bit LEDC 输出占空比。未发现两者共享资源或相互写寄存器的
     路径。
  2. `I2C_Class::start()` / `stop()`（`I2C_Class.inl:44-60`）只是转发到
     `m5gfx::i2c::beginTransaction()` / `endTransaction()`，`I2C_Class` 不重试失败事务。
     因此 If 电气层出现 NACK，会直接反馈给调用方，与报告"重试即成功"吻合。
  3. 报告中的条件（亮度 0/255 无失败、PWM 频率越低失败越少、I2C 降速不降低每秒次数）
     与 PWM 开关噪声通过电气耦合进入 I2C 的假设一致，但仅凭源码与模拟器无法判定。
- 改动范围：仅只读分析、构建探针并在本地虚拟 Dial 运行；未修改上游、未 push、未关闭 Issue。

## 虚拟设备验证

- 本机 Device Service 存在 `dial` profile（`esp32sim`，board `m5stack-dial`，
  8 MiB Flash，240x240 GC9A01，支持 0x38 触摸与 0x51 RTC 模型），因此按流程实际创建
  会话运行。
- 探针 `code/i2cnack473.ino` 与报告代码同路径：`cfg.internal_rtc=false`、`M5.begin(cfg)`、
  `M5.In_I2C.begin()`、`M5.Display.setBrightness(...)`，循环执行地址-only
  `start(0x51/0x38, false, freq)` 与 `stop()` 并统计失败数。
- 结果（session `c4de19dfcc9e47eabf9011cdde3146de`，runtime commit
  `3266dad3a5a506ff530ff2752d913a9bff5560ca`）：

| 阶段 | 亮度 | I2C 频率 | fail | total |
| --- | --- | --- | --- | --- |
| br128_400k | 128 | 400 kHz | 0 | 86,382 |
| br0_400k | 0 | 400 kHz | 0 | 43,198 |
| br255_400k | 255 | 400 kHz | 0 | 43,200 |
| br128_100k | 128 | 100 kHz | 0 | 13,778 |

- 探针输出 `PROBE_START board=12 w=240 h=240 in_i2c=1` 与 `PROBE_DONE`，见
  `evidence/serial.log`。framebuffer 240x240 为空白（`nonblack_pixels=0`，探针不绘图）。
- 模拟器模型边界（源码核实）：
  - `esp-periph/src/i2c.rs` 中 `I2cDevice::start()`/`write()` 返回 ACK，只有没有设备
    响应地址时才置 NACK；设备响应是确定性的，不模拟边沿噪声或模拟量耦合。
  - `esp-periph/src/ledc.rs` 只记录高电平占空比，注释明确 `"No pulse edges are
    synthesized"`。
  - Dial 补丁 `0098-atoms3-rgb-and-dial-board.patch` 在总线上挂载 `ft5x06` (0x38) 与
    `pcf8563` (0x51)。
- 因此虚拟 Dial 上的 0 次失败不能用于否定报告的实机现象，也不能用于确认根因。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| code-level | PASS | 引脚表、Dial 板级 PWM 配置、`Light_PWM` 与 `I2C_Class` 路径核对 |
| build | PASS | M5Unified/M5GFX 0.3.1，M5Dial 8 MiB merged 镜像构建成功 |
| virtual-device | PARTIAL | 虚拟 Dial 成功启动并运行四阶段探针，均为 0 NACK；模型无电气耦合，未能复现 |
| hardware | NOT RUN | 当方测试环境无 M5Dial 实机；未做波形/上拉测量 |

## 未覆盖项

- M5Dial 实机上复现该 NACK 与示波器/逻辑分析仪波形：`NOT RUN`。
- 内部 I2C 外置上拉电阻的电路图复核：`NOT RUN`（正文仅引用作者描述）。
- M5Unit-RTC 的重试规避实现：`NOT RUN`。
- M5Unified 是否应加入 I2C 重试：本报告不提出上游改动，未实施补丁。

## 回滚与清理

- 本轮只读，无上游改动；虚拟会话取证后已停止（`state=stopped`），未清理历史记录。

## 已发布回复

- <https://github.com/m5stack/M5Unified/issues/473#issuecomment-7909405579>（1 条，日文；
  Issue 保持 `OPEN`）。
- 回复中引用的公开记录：commit `a55d42c6c2b7ec32a21518ea6458dbc17c70b9c6`；
  原文见 `evidence/reply.md`。

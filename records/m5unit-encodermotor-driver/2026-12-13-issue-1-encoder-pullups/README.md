# M5Unit-EncoderMotor-Driver #1: U233 encoder inputs have only four internal pull-ups

- 日期：`2026-12-13`
- 结果：`REVIEW`（code-level verification；hardware validation `NOT RUN`，virtual-device validation `NOT RUN`）
- 工作类型：`issue`
- 条目：[m5stack/M5Unit-EncoderMotor-Driver#1](https://github.com/m5stack/M5Unit-EncoderMotor-Driver/issues/1)，
  作者 tgarsiel，英文，OPEN，复核时 0 条评论
- 源码：
  - `m5stack/M5Unit-EncoderMotor-Driver-Internal-FW` @
    `df428986c8fd3e9743257e4bd603d693adc262fe`（`gpio.c`、`motorencoder.c`、`main.h`）
  - `m5stack/M5Unit-EncoderMotor-Driver` @
    `9f0196675c2e88d206d6bd7fd3d398aba8e5c9fb`（issue 所在库，仅用于条目状态）
  - U233 schematic `4Encoder_2026_07_08_10_46_52.pdf`（页面标注 2026-11-13）
  - STM32F030C8T6 datasheet DocID024849 Rev 1
- 环境：macOS 本机，gh CLI 只读；无 U233 实机；本机 Device Service 仅有虚拟设备，实时清单 45 个型号中没有 U233。

## 结论

1. **内部上拉只有 4/8。** 默认 AB 模式下每个通道只有 A 相输入启用内部上拉（PA6、PA4、PB7、PB9），
   B 相（PA7、PA5、PB6、PB8）显式配置为 `LL_GPIO_PULL_NO` 浮空输入；BA 模式反过来，仍然只有 4 路。
2. **裸开漏编码器不能直接可靠工作。** 未上拉的那一相正是 EXTI 中断里用来判方向的电平输入，
   开漏输出加上无自带上拉时该脚浮空，方向与位置都不可定义；需要外部上拉（4 路至少，8 路更好）。
3. **并非四路都 5V 容忍。** 通道 1/2（J5/J6）是 PA6/PA7、PA4/PA5，`TTa`（3.3V 容忍、直连 ADC），
   绝对最大输入 4.0V；通道 3/4（J7/J8）是 PB7/PB6、PB9/PB8，`FTf`（5V 容忍）。此外数据手册要求
   引脚高于 VDD+0.3V 时必须关闭内部上拉，而固件保持开启，所以 5V 高电平即使在 3/4 通道也不在
   数据手册条件内。
4. **推荐 3.3V 上拉，4.7kΩ–10kΩ。** 开漏输出的高电平由上拉决定，编码器仍可由接头 5V 供电；
   5V 上拉在通道 1/2 超绝对最大值，在 3/4 与已启用的内部上拉冲突。接头不引出 3.3V，需要从板上
   `MCU_3V3`（如 C29）取，或外部供 3.3V。

- 已发布回复：<https://github.com/m5stack/M5Unit-EncoderMotor-Driver/issues/1#issuecomment-7675250032>（1 条英文评论；issue 保持 OPEN，未 push、未改他人仓库）。

## 关键证据

- `evidence/issue-1.json`：条目状态、作者、0 评论、正文原文。
- `evidence/source-gpio-excerpt.txt`：`gpio.c` 的 AB / BA 两段 GPIO 配置，含 1-based 行号；
  AB 段 `:286-357`，BA 段 `:371-442`。
- `evidence/source-motorencoder-excerpt.txt`：EXTI 中断按另一相电平判方向，`:87-123`（AB）与
  `:130-158`（BA）。
- `evidence/u233-schematic.pdf`：官方原理图原文件（sha256 `d5472ca6…f6b7d`）。
- `evidence/schematic-encoder-inputs.png`：8 颗 1kΩ 串联电阻区域截图；E 网络上没有任何上拉。
- `evidence/schematic-notes.md`：电阻位号、MCU 引脚、J5–J8 引脚与网络上拉核查。
- `evidence/datasheet-pin-types.md`：PA4–PA7 / PB6–PB9 的 I/O 结构、绝对最大输入、RPU 与
  Table 44 note 3。
- `evidence/reply.md`：发布的英文回复全文。

## 文件

- `report.md`：完整分析
- `run.json`：结构化记录
- `evidence/`：原始条目、源码摘录、原理图、数据手册摘录、回复

## 未覆盖项

- **hardware validation：`NOT RUN`。** 没有 U233 实机与开漏编码器，未测量内部上拉的实际阻值、
  上升沿、通道 1/2 在 5V 下的实际钳位行为。
- **virtual-device validation：`NOT RUN`。** 本机 Device Service 实时设备清单（45 个型号）没有
  U233 / 编码器电机型号；编码器前端在单元内的 STM32F030 上，ESP32 侧虚拟设备无法观察其 GPIO。
- **编码器板自带上拉情况未确认。** 未取得 Adafruit 4639 编码器板的原理图；回复按“无自带上拉”给建议，
  并提示读者先核对。
- **固件二进制版本未核对。** 只审了内部固件仓库 `main` 的 `df42898`，没有读取实机
  `getFirmwareVersion()`，不能确认用户手里的单元是否同版本。
- **BA 模式的中断配置未做运行时验证。** 只按源码描述 4/8 上拉；未验证模式切换后的实际效果。

# M5Unified #446 后续：0.3.1 发布版的 PCF8563 定时器保留复测

- 日期：`2026-11-29`
- 结果：`PARTIAL`（virtual-device validation；hardware validation、实际计时/触发与断电唤醒为 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：[m5stack/M5Unified#446](https://github.com/m5stack/M5Unified/issues/446)，
  maintainer `ainyan03` 于 2026-11-29T04:03:58Z 的评论（[link](https://github.com/m5stack/M5Unified/issues/446#issuecomment-7250426523)：
  0.3.1 发布，更新后请确认）
- 对象发布：M5Unified `0.3.1` = `fb20bf98cf73416bf15e004cd4b2237972900f7d`
  （lightweight tag，指向 `master`）；M5GFX `0.3.1` = `504242a08f9f0518455596316cd83e92c66aeb10`
- 已评审修正：PR [#447](https://github.com/m5stack/M5Unified/pull/447) head
  `4a0ebfd74ec5f2fd0087fd025e7d4c36b6261e6a`，合并 commit `dae3b5d04e6ad5f91ac72a89da09d427a0e20543`
  （0.3.1 的祖先，ahead 23 / behind 0）
- 环境：macOS arm64；ESP-IDF v6.1（`fff9895c82d744c7237be8847347bdd1b07c6643`）；
  本机 Device Service 的 `dial` profile（M5Dial / QEMU / PCF8563 寄存器模型）

## 结论

0.3.1 上，作者说明的四个行为点在寄存器层面全部成立：

- `cfg.disable_rtc_irq = false`：`M5.begin()` 后 `Timer_control (0x0E)` 保持 `0x82`
  （TE=1、TD=10b=1 Hz）；`clearIRQ()` 后、`Rtc.begin()` 再执行后也保持 `0x82`，TIE 未变。
- `clearIRQ()` 只清 `Control_status_2 (0x01)` 的 TF/AF，不停止定时器。
- `setTimerIRQ(0)` 与 `disableIRQ()` 都把 `0x0E` 置为 `0x03`（TE=0、TD=11b=1/60 Hz）；
  `disableIRQ()` 同时清 `0x01`。
- 默认 `disable_rtc_irq = true` 的全新启动路径：预置 `0x82` 后只调用一次 `M5.begin()`，
  结果为 `0x03`，定时器停止。

0.3.1 的 `PCF8563_Class.inl` 与 2026-11-21 已复测的 develop 合并 commit `dae3b5d`
完全一致（diff 0），因此本轮结果与 develop 复测一致，说明发布版确实带上了 #447。
Issue 保持 `OPEN`，未关闭、未 push 上游、未改他人仓库。

## 证据等级

`virtual-device validation`：M5Dial / QEMU / PCF8563 寄存器模型；M5Unified 0.3.1 +
M5GFX 0.3.1，ESP-IDF v6.1。QEMU 模型只实现时间寄存器，没有倒计时 / TF / INT 逻辑，
所以“定时器实际持续触发”和“电源断→RTC 起床”仍为 `NOT RUN`，CoreInk 实机也为 `NOT RUN`。

## 关键证据

寄存器读回（`0x0E` / `0x01` / `0x0F`，十六进制；完整表见
`evidence/register-readback.txt`）：

| 阶段（`disable_rtc_irq=false`） | `0x0E` | `0x01` | `0x0F` |
| --- | --- | --- | --- |
| 预置（TE=1, TD=1 Hz, TIE=1） | `0x82` | `0x01` | `0x02` |
| `M5.begin()` 后 | `0x82` | `0x01` | `0x02` |
| `clearIRQ()` 后 | `0x82` | `0x01` | `0x02` |
| 再次 `Rtc.begin()` 后 | `0x82` | `0x01` | `0x02` |
| `setTimerIRQ(0)` 后 | `0x03` | `0x08` | `0x02` |
| `setTimerIRQ(3000)` 后 | `0x82` | `0x09` | `0x03` |
| `disableIRQ()` 后 | `0x03` | `0x00` | `0x03` |

默认 `true` 的全新启动（另一次 boot，只调用一次 `M5.begin()`）：

| 阶段 | `0x0E` | `0x01` | `0x0F` |
| --- | --- | --- | --- |
| 预置（TE=1, TD=1 Hz） | `0x82` | `0x01` | `0x02` |
| `M5.begin()`（默认 `disable_rtc_irq=true`）后 | `0x03` | `0x00` | `0x02` |

- 构建：主探针 merged BIN 511744 bytes，SHA256 `6af24fe3…11cf0c`；
  默认路径变体 511312 bytes，SHA256 `322025ac…f9d0bc`。见 `evidence/build-info.txt`。
- 运行：`dial` / QEMU，board autodetect `board_M5Dial`；session
  `5810cffc97c345d89386d9e4336d4ec9`（主）、`7391bf3e63e948c09bba3b7123cfdcf9`（默认）。
- 串口标记：`PCF8563_446_031_BOOT M5UNIFIED=0.3.1` → `PCF8563_446_031_DONE` /
  `PCF8563_446_031_DEFAULT_DONE`。见 `evidence/serial-main.log`、`evidence/serial-default.log`。
- 发布源一致性：0.3.1 tag 是 `dae3b5d` 的后代，且 `PCF8563_Class.inl` 与 `dae3b5d`
  字节一致。见 `evidence/tag-facts.txt`。

## 文件

- `report.md`：完整报告（tag 核对、构建、运行、结果、边界、方法注意事项）
- `run.json`：结构化记录
- `evidence/tag-facts.txt`：tag、祖先关系、`PCF8563_Class.inl` 哈希与关键代码
- `evidence/build-info.txt`：工具链、命令、镜像大小与 SHA256
- `evidence/device-profile.txt`：运行前查到的 `dial` profile 能力
- `evidence/register-readback.txt`：两轮寄存器读回表
- `evidence/serial-main.log`、`evidence/serial-default.log`：原始串口输出
- `evidence/session-summary.json`：session 与串口哈希
- `code/pcf8563-446-031/`：可重建的最小 ESP-IDF 工程与 Device Service 运行脚本

## 已发布回复

- <https://github.com/m5stack/M5Unified/issues/446#issuecomment-7250517525>
  （1 条，日语；Issue 仍 `OPEN`，未关闭、未 push、未改他人仓库）

## 未覆盖项

- `hardware validation`：`NOT RUN`。本机没有 CoreInk 或其他 PCF8563 实机，Device Service
  也没有 CoreInk profile。
- 定时器继续计数、TF 置位、INT 引脚触发：`NOT RUN`（QEMU 模型无倒计时逻辑，`0x0F` 不递减）。
- 实际电源断→RTC 起床的重复周期，含 `M5.Power.timerSleep(seconds)`：`NOT RUN`。
- 其他 PCF8563 板卡的初始化差异：`NOT RUN`；本轮只覆盖同一 `PCF8563_Class` 驱动路径。
- 0.3.1 的 Arduino Library Manager / PlatformIO 摄入：`NOT RUN`（与本次行为确认无关）。

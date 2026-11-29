# M5Unified #446 / 0.3.1：PCF8563 定时器跨 `M5.begin()` 行为复测

## 背景

2026-11-20，报告者 `atgcgcta` 指出 `PCF8563_Class::begin()` 会向 `Timer_control (0x0E)`
写入 `0x03`，导致重启前设置的 PCF8563 定时器在 `M5.begin()` 时被停掉，且
`cfg.disable_rtc_irq = false` 无法规避。PR #447 将 `begin()` 改为“运行中的定时器保持原值”，
`disableIRQ()` 改为写入 `0x03`（TD=1/60 Hz），并已合并（`dae3b5d`）。

2026-11-29T04:03:58Z，maintainer `ainyan03` 宣布包含该修正的 M5Unified 0.3.1 发布，并请求
更新后确认。本轮任务即：确认 0.3.1 的实际代码与发布行为，并给出可与 2026-11-21 develop
复测对照的寄存器证据。

## 发布源核对

| 项目 | 值 |
| --- | --- |
| M5Unified tag `0.3.1` | `fb20bf98cf73416bf15e004cd4b2237972900f7d`（lightweight tag） |
| tag commit | `Merge pull request #460 from m5stack/develop`，2026-11-29 12:53:53 +0900 |
| release published_at | 2026-11-29T03:54:35Z，target `master` |
| 与 `dae3b5d` 的关系 | GitHub compare：status `ahead`，ahead 23 / behind 0 |
| `src/utility/rtc/PCF8563_Class.inl` | 与 `dae3b5d` diff 为空；SHA256 `1de5e08c…f14a70b` |
| M5GFX 配对 | tag `0.3.1` = `504242a08f9f0518455596316cd83e92c66aeb10`；依赖 `>=0.3.1` |

`begin()`（`PCF8563_Class.inl:13-30`）读取 `0x0E`，仅当 TE=0 时写 `0x03`；
`disableIRQ()`（`:278-291`）写 `0x0E=0x03` 并清 `0x01`。这与 release note 的描述一致。

## 构建

- 全新 `git clone --depth 1 --branch 0.3.1` 获取两个公开仓库。
- ESP-IDF v6.1（`fff9895c82d744c7237be8847347bdd1b07c6643`），xtensa-esp32s3-elf GNU 15.2.0。
- 目标 esp32s3、8 MB flash、无 PSRAM；`IDF_COMPONENT_MANAGER=0`，只链接固定的本地
  M5Unified 0.3.1 与 M5GFX 0.3.1。
- 探针工程基于 2026-11-21 develop 复测的同一最小 sketch，适配 0.3.1 并打印版本宏。
- 主探针：app 446208 bytes，merged 511744 bytes，merged SHA256 `6af24fe3…11cf0c`。
- 默认路径变体（`-DPROBE_DEFAULT_ONLY=1`）：app 445776 bytes，merged 511312 bytes，
  SHA256 `322025ac…f9d0bc`。

构建 PASS；无与 RTC 路径相关的编译告警。

## 运行

运行前查询本机 Device Service，`dial` profile 存在且 `backend_ready=true`，具备
`qemu` 运行时；没有 CoreInk profile。选择 `runtime=qemu` 以使用 PCF8563 寄存器模型。

| 项目 | 主探针 | 默认路径变体 |
| --- | --- | --- |
| session | `5810cffc97c345d89386d9e4336d4ec9` | `7391bf3e63e948c09bba3b7123cfdcf9` |
| artifact SHA256 | `6af24fe3…11cf0c` | `322025ac…f9d0bc` |
| firmware SHA256 | `54ff2204…f7f788` | `c16bba27…9b2b034` |
| 串口 bytes / CRLF | 4133 / 82 | 3785 / 73 |
| 串口归一化 SHA256 | `c13ba558…7a76af` | `fd1bb740…628734` |
| 完成标记 | `PCF8563_446_031_DONE` | `PCF8563_446_031_DEFAULT_DONE` |

两次运行都自动识别为 `board_M5Dial`，RTC 初始化成功（`rtc=1`）。

## 结果

主探针（`cfg.disable_rtc_irq=false`，预置 `0x0E=0x82`）：

- `M5.begin()` 后 `0x0E=0x82`，TE=1、TD=10b（1 Hz），TIE=1；
- `clearIRQ()` 后仍为 `0x82`，`0x01` 仍为 `0x01`；
- 再次 `Rtc.begin()` 后仍为 `0x82`；
- `setTimerIRQ(0)` 后 `0x0E=0x03`、`0x01=0x08`（TIE 清除）；
- `setTimerIRQ(3000)` 后 `0x0E=0x82`、`0x01=0x09`、`0x0F=0x03`；
- `disableIRQ()` 后 `0x0E=0x03`、`0x01=0x00`。

默认路径变体（`disable_rtc_irq=true`，预置 `0x0E=0x82`，单次 `M5.begin()`）：

- `0x0E=0x03`、`0x01=0x00`，定时器停止。

以上与 2026-11-21 develop `dae3b5d` 的复测结果逐项一致，且与 release note 的四点说明一致。
因此 0.3.1 的发布内容确实包含 #447，所请求的“更新后确认”在可执行的虚拟设备层面完成。

## 方法注意事项

`M5Unified::begin()` 在 `_board` 已知后立即返回（`src/M5Unified.hpp:344-346`），因此同一
boot 内第二次 `M5.begin()` 不会重新执行 RTC 初始化。验证默认 `true` 路径时必须使用全新
boot，并只调用一次 `M5.begin()`；本轮用独立镜像 `-DPROBE_DEFAULT_ONLY=1` 实现，避免把
“第二次 begin 未执行”误读为“默认路径未停止定时器”。

## 兼容性与影响面

本记录不修改任何上游代码。0.3.1 的行为变化（`disable_rtc_irq=false` 时保留定时器，
`clearIRQ()` 不停止，`disableIRQ()` 写 `0x03`）与 PR #447 的描述一致；默认 `true`
仍停止定时器。未评估其他 PCF8563 板卡的实际时序与功耗。

## 回滚

无需回滚：未修改源码、未 push 上游、未关闭 Issue。本轮只新增本记录与一条 Issue 评论。

## 未覆盖项

- CoreInk 或其他 PCF8563 实机：`NOT RUN`（本机与 Device Service 均无）。
- 定时器实际倒计时、TF 置位、INT 引脚波形：`NOT RUN`（QEMU 模型无此逻辑）。
- 电源断→RTC 起床的重复周期（含 `M5.Power.timerSleep(seconds)`）：`NOT RUN`。
- 其他 PCF8563 板卡的初始化差异：`NOT RUN`。
- 0.3.1 经 Arduino Library Manager / PlatformIO 的摄入：`NOT RUN`（不影响本次行为结论）。

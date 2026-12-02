# M5Unified #461 M5StickS3 声音异常的虚拟设备复查

- 日期：`2026-12-02`
- 结果：`PARTIAL`（virtual-device validation：数字 PCM 与 PM1 状态在 0.3.0/0.3.1 间一致；
  实机声学、模拟段、作者完整应用为 `NOT RUN`，根因未定位）
- 工作类型：`issue`
- 问题来源：[m5stack/M5Unified#461](https://github.com/m5stack/M5Unified/issues/461)
  作者 Senshu-hiro2 的新评论（2026-12-02T14:02:32Z）
- 源码版本：M5Unified `0.3.0` = `96576a14247ddc935149145aa6b51943464120f1`，
  `0.3.1` = `fb20bf98cf73416bf15e004cd4b2237972900f7d`；M5GFX `0.3.0` /
  `0.3.1` = `28d47949…` / `504242a0…`
- 环境：macOS arm64；arduino-cli 1.6.0；`esp32:esp32@3.3.13`（xtensa-esp-elf 14.4.0）；
  esp32sim 虚拟 StickS3（8 MiB Flash / 8 MiB PSRAM，`PROBE_BOARD=26`，Speaker 22050 Hz）

## 结论

对作者给出的 `M5.Speaker.tone(freq, ms, -1, stopPrev)` 调用形，在虚拟 M5StickS3 上比较
M5Unified 0.3.0 与 0.3.1（另加 0.3.0 + M5GFX 0.3.1 的混合组合）：

- 三组 I2S 输出 PCM 的公共前缀 **280,972 bytes（约 6.37 秒，覆盖 1 秒单音 + 40 次短 SFX）
  逐字节完全一致**（SHA-256 `c9323688…`）；
- 0.3.0 与 0.3.1 延长到 **524,288 bytes（约 11.9 秒）仍完全一致**（SHA-256 `4dd51c0c…`）；
- M5PM1 的 `pa-enabled`、`0x11=0x0C`、`0x16=0x00` 与寄存器前 24 字节在三组中相同。

0.3.1 对 M5StickS3 音频/PA 路径的源码改动只有 M5PM1 `0x16` 的 GPIO3 功能位清理
（0.3.0 误清 gpio1 的 bit 3，0.3.1 清 gpio3 的 bit 7:6）。该字段为 0 时两者写入结果相同；
其余 `Speaker_Class` 变化只是为 `M5.Buzzer` 增加第 9 个内部通道，公开通道 0..7 的
`tone()`/混音路径未变。

因此，**虚拟设备上不能把该症状归因于 0.3.1 的 tone 生成或公开通道混音路径**。实机模拟功放、
电源跌落、作者完整 GAME 应用仍未验证，回复中只向作者索取可区分的信息，不给出根因断言。

Issue 保持 `OPEN`，未关闭、未 push 上游、未改他人仓库，只发 1 条日语回复。

## 证据等级

`virtual-device validation`：esp32sim StickS3 上真实启动 0.3.0/0.3.1 固件，通过 Device Service
的 `speaker_capture` 抓取 I2S PCM，并读取 M5PM1 模型状态。**不是** hardware validation：
没有实机声学、模拟增益、扬声器或电池压降测量；也没有运行作者的完整应用。

## 文件

- `report.md`：完整报告（源码差异、probe、结果、限制、向作者索取的信息）
- `run.json`：结构化记录
- `evidence/probe-sfx.ino`：probe 源码（1 秒 880 Hz + 40 次短 SFX）
- `evidence/builds.txt`：工具链、库 commit、三组构建与 merged SHA-256
- `evidence/source-diff.txt`：0.3.0→0.3.1 的 StickS3 音频相关 diff 与说明
- `evidence/pcm-compare.txt`：PCM 前缀对比、metrics、PM1 状态
- `evidence/pcm-compare.py`：PCM 前缀对比脚本
- `evidence/summary-*.json`：三组运行摘要（已去掉 session id）
- `evidence/serial-031.log`：0.3.1 probe 串口标记
- `evidence/issue-thread.md`：条目时间线与最新评论原文

## 未覆盖项

- 实机 M5StickS3 声音、PA/扬声器、电源与电池压降：`NOT RUN`。
- 作者完整 GAME 应用（`bgm::onSfx()`、定时器/中断、长时间运行）：`NOT RUN`。
- 作者环境 `m5stack:esp32@3.3.10` + Arduino IDE 2.3.11：`NOT RUN`；本轮用
  `esp32:esp32@3.3.13` + arduino-cli，库代码相同但核心版本不同。
- M5Unified 0.3.1 + M5GFX 0.3.0 的错配组合：`NOT RUN`（0.3.1 声明要求 M5GFX >= 0.3.1）。
- 复位后 M5PM1 `0x16` 保留非 0 的硬件状态：`NOT RUN`；虚拟模型观察到 0。

## 已发布回复

- <https://github.com/m5stack/M5Unified/issues/461#issuecomment-7348418396>（1 条，日语；Issue 仍 `OPEN`，未关闭、未 push 上游、未改他人仓库）
- 回复中引用的公开记录：commit `b60d999b`（报告发布时）；回复原文见 `evidence/reply.md`

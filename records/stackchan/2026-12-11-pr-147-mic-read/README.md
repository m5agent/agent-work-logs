# StackChan PR #147 CoreS3 麦克风读取失败上报复核

- 日期：`2026-12-11`（UTC；本机为 2026-12-12 CST）
- 结果：`PASS`（virtual-device validation + host-level test）；物理硬件 `NOT RUN`
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/StackChan/pull/147
- GitHub 回复：https://github.com/m5stack/StackChan/pull/147#issuecomment-7627298099
- 源码版本：`m5stack/StackChan @ 287c8e19ee736459c43d3bfdd73dc0c8b5638964`（PR head；base `8d3675f9508b63b2838b3de54f2ce2ebb8c2aac7`，v1.6.2）
- 上游依赖：`78/xiaozhi-esp32 @ v2.5.2`（`49b4380b3faa0ceadd28a3e78aaf0f311c46c57e`）
- 环境：macOS arm64；ESP-IDF v6.1；本机 Device Service `stackchan` profile（esp32sim、`m5stack-stackchan`、ESP32-S3、16 MiB Flash / 8 MiB PSRAM）

## 结论

PR #147 只改 `firmware/patches/xiaozhi-esp32.patch` 中的 `CoreS3AudioCodec::Read()`：
输入未启用、`samples <= 0` 或 `esp_codec_dev_read()` 返回非 `ESP_CODEC_DEV_OK` 时返回 0，
成功时仍返回请求的样本数。复核未发现阻塞问题：

- 内层补丁可干净应用到 `xiaozhi-esp32 v2.5.2`；base patch 与 PR patch 应用到同一棵树的差异
  只有 `cores3_audio_codec.cc` 一个文件，blob 与 diff 头 `84c4af6 -> 8d46b51` 一致。
- Host harness 直接执行两个版本的 `Read()` 原文：main 在五个单次用例中只通过 1 个（加入
  error→success 序列为 1/6），PR 为 5/5（6/6）。
- 在 `stackchan` 虚拟设备上做一个可复现的 A/B：两个镜像都在 “SETUP → Hardware Test →
  Microphone” 触发同一个 I2S TDM RX 读失败（`ESP_FAIL`, `0xffffffff`）。PR 版把失败上报，
  波形采集日志出现 `mic waveform capture failed`，Record Test 在约 1.01 s 内以
  `mic test captured no audio` 结束；base 版沿用旧 `Read()`，同样的读失败被当成成功，
  没有任何失败标记，Record Test 进入 `Recording...` 后一直未上报失败，直至会话被停止。
- 调用方链路与 PR 描述一致：`AudioCodec::InputData()` 以 `samples > 0` 判断成功；
  `AudioService::ReadAudioData()` 失败时不刷新 `last_input_time_`；`AudioInputTask`
  使用既有的 10 ms `vTaskDelay` 重试，不会空转。

因此本记录支持“该修复正确、错误路径可观测且不改变成功路径”的结论。证据等级为
**virtual-device validation + host-level test**；物理 CoreS3/StackChan 音频与 live AI.AGENT
流均 `NOT RUN`。

## 关键证据

- 补丁范围：`evidence/patch-apply.txt`；应用后树差异只有 `cores3_audio_codec.cc`。
- Host test：`evidence/host-test.txt`；base `RESULT 1/6`，PR `RESULT 6/6`。
- 构建与镜像：`evidence/build.txt`；PR app `3,777,760 B`，merged `12,857,054 B`，
  SHA256 `7c46ae5a…5b528`；base merged `c885d63e…6b2e`。
- 虚拟设备 A/B：`evidence/virtual-ab-summary.txt`，PR 会话 `d53656f2…`，base 会话
  `9f3153e3…`，同一 16 kHz mono WAV fixture（`d7599881…`）。
- PR 串口摘录：`evidence/pr-session/serial-excerpt.txt`（53 条
  `mic waveform capture failed`、2 条 `captured no audio`、66 条 line 244 错误）。
- Base 串口摘录：`evidence/base-session/serial-excerpt.txt`（0 条
  `mic waveform capture failed`、0 条 `captured no audio`、142 条 line 240 错误）。
- 截图：PR 版 `04-mic-test-failed.png`；base 版 `02-recording-stuck.png` /
  `03-recording-stuck-later.png`。

## 文件

- `report.md`：完整复核报告
- `run.json`：结构化记录
- `code/`：可重建的 host harness、`run.sh` 与麦克风 WAV 生成脚本
- `evidence/`：补丁、host test、构建、串口摘录与虚拟设备截图

## 未覆盖项

- **物理硬件 `NOT RUN`**：没有 CoreS3/StackChan 实机音频采集；作者此前的 closed-codec
  实机观察仅作为作者陈述引用，未独立复现。
- **live AI.AGENT `NOT RUN`**：未接 MQTT/WebSocket 服务；本轮的音频路径是设备本地的
  Hardware Test，不是 AI 对话链路。
- **虚拟模型读失败未定根因**：`stackchan` profile 的 I2S TDM RX 对本次读取返回 `ESP_FAIL`；
  没有区分是 fixture 格式还是 TDM 模型限制。该错误在两个镜像上一致出现，因此只用于验证
  非 OK 返回的处理，不代表物理麦克风会失败。
- **base UI 停在 `Recording...`**：可能与读循环之后独立的 codec TX-open 路径有关；本记录
  只把“未出现任何读失败上报”作为对比依据，不把停顿归因于 PR 之外的代码。
- **短读但返回 OK 的情况**：`esp_codec_dev_read()` 不暴露字节数，本 PR 与旧代码都无法区分
  “返回 OK 的短读”；本轮未覆盖。

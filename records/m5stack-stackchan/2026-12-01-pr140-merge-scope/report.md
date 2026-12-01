# 报告：StackChan #140 合并面更正

## 1. 背景

2026-12-01T11:34Z 我回复作者时写了一句：“默认关闭并不等于原厂 + 麦克风修复，同一补丁还改了
摄像头采集生命周期、OTA 激活码处理、I²C 辅助函数与 WiFi 配网虚函数化，这些都没有守卫。”

作者在 12:20Z 回复：这些改动已经在 StackChan 的 base 分支里，PR 前后完全一致；麦克风读修复默认
生效，播放试验默认关闭；额外诊断属于后续工作。并给出 base patch 的 `#L101` 与 PR diff 两个链接。

## 2. 方法

1. 取两份 patch 同一文件：base `28b9f0c8` 与 head `42b7dc27` 的
   `firmware/patches/xiaozhi-esp32.patch`。
2. 以 `^diff --git ` 切分为段落，逐段计算 SHA256 并比较（脚本输出见
   `evidence/section-compare.txt`）。
3. 对“仅 head 有”与“两侧不同”的段落，逐条检查新增行的 `#ifdef` 归属，得到
   `evidence/guard-inventory.md`。
4. 用 Kconfig 文件确认两个开关的默认值。
5. 用上游 `49b4380b` 的 `audio_codec.cc` 与 `audio_service.cc` 追调用链，确认返回 0 的运行时后果。

## 3. 结果

段落比对（15 段）：

- 两侧完全一致：`main/application.h`、`main/boards/common/esp_video.cc`、
  `main/boards/common/esp_video.h`、`main/boards/common/i2c_device.cc`、
  `main/boards/common/i2c_device.h`、`main/boards/common/wifi_board.h`、
  `main/ota.cc`、`main/ota.h`、`main/boards/m5stack/core-s3/cores3_audio_codec.h`。
- 仅 head 有：`main/audio/audio_service.cc`、`main/audio/audio_service.h`、
  `main/protocols/mqtt_protocol.cc`、`main/protocols/protocol.h`。
- 两侧不同：`main/application.cc`、`main/boards/m5stack/core-s3/cores3_audio_codec.cc`。

守卫判定：

- `application.cc`：`prefer_websocket` 在 `STACKCHAN_AI_AUDIO_TRIAL` 下取 OTA 的 WS 可用性，
  否则是 `constexpr false`；调用点把该值传入 `PushPacketToDecodeQueue`（上游签名本来就有
  `bool wait = false` 默认值，见 `audio_service.h:144`），关闭时取值与上游一致。5 处
  metrics 调用全部在 `STACKCHAN_AI_AUDIO_METRICS` 下。
- `audio_service.cc/h`、`protocol.h`、`mqtt_protocol.cc`：新增内容全部在
  `STACKCHAN_AI_AUDIO_METRICS` 下（含 `missing_before`/`reply_id` 字段）。
- `cores3_audio_codec.cc`：`.dma_desc_num = 8` 在 `STACKCHAN_AI_AUDIO_TRIAL` 下，否则仍是
  `AUDIO_CODEC_DMA_DESC_NUM`；`Read()` 的重写**没有守卫**。
- `firmware/main/Kconfig.projbuild`：两个符号均 `default n`。

结论：作者对合并面的描述准确；我上一轮把 base 已有内容记成了 PR 增量。

## 4. 唯一无条件改动的运行时后果

`Read(int16_t* dest, int samples)` 旧实现无论 `esp_codec_dev_read` 成功与否都 `return samples`，
失败时调用方会把未读缓冲区当作已读数据继续使用。新实现在输入未开、`samples <= 0` 或读返回非
`ESP_CODEC_DEV_OK` 时返回 0。

调用链（上游 `49b4380b`）：

- `main/audio/audio_codec.cc:17-19`：`InputData` 仅在 `samples > 0` 时返回 true。
- `main/audio/audio_service.cc:220-225`：`ReadAudioData` 在 `InputData` 为 false 时返回 false。
- `main/audio/audio_service.cc:321-323`：`AudioInputTask` 落到 `vTaskDelay(pdMS_TO_TICKS(10))`，
  所以持续失败是每次 10 ms 的重试，不会忙等。
- `main/audio/audio_service.cc:228`：`last_input_time_` 只在成功读之后刷新；
  `CheckAndUpdateAudioPowerState`（`:833`）因此在连续失败 `AUDIO_POWER_TIMEOUT_MS` 后停输入，
  下一次 `ReadAudioData` 会重新 `EnableInput(true)`。

这解释了“跳过未读缓冲区并重试”，也说明失败路径不会空转。作者在板上复现的是读错误本身；
该修复对可听断续的效果没有单独测量，本轮不把它计入合并理由。

## 5. 限制

- 无构建、无虚拟设备运行、无实机。`stackchan`（esp32sim）profile 可启动并初始化 codec，
  但没有 AI.AGENT 传输与音频，无法观测本次增量。
- `esp_codec_dev_read` 在真实 I²C/TDM 上的失败率、错误码分布：`NOT RUN`。
- 摄像头/OTA/I²C/WiFi 段落与本 PR 无关，未评审其正确性。

## 6. 回滚

无需回滚：本轮只读比对与文档记录，未改动仓库代码、未 push 上游、未关闭 PR。

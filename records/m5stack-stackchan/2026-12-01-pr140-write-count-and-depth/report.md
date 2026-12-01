# Report：StackChan #140 写返回值归属与欠载深度字段

## 1. 背景

`m5stack/StackChan#140` 是 CoreS3 StackChan 上 AI.AGENT 语音断续的可选播放试验。作者用实机测得
一条 92.13 s 回复的计数行：

```text
firmware id=1 end=stop rx=1491 seq_missing=-1 state_drop=0 queue_full_drop=0 queue_full_wait=931 writes=1491 starvation=230 max_empty_ms=153 abort_to_drain_ms=-1
```

作者本轮提出三点：

1. 931 个入包在解码队列满时等待，零丢包；230 次播放空等当时没有记录队列深度。
2. 建议在空等处同时记录解码队列深度与 `decode_in_flight_`，以判断“队列为空时解码器是否仍在工作”；
   时间戳可把空等与扬声器录音对齐。
3. 纠正：被测固件的补丁已经检查驱动写状态并返回成功写入的样本数，是调用方丢弃了该计数，
   因此 `writes=1491` 只是输出函数调用次数。

## 2. 纠正与核对

上一轮回复写的是“`CoreS3AudioCodec::Write` 仍丢弃 `esp_codec_dev_write` 的返回”，并链接了
`78/xiaozhi-esp32@49b4380b` 的 `main/boards/m5stack/core-s3/cores3_audio_codec.cc:241-248`。
那是**未打补丁**的上游实现；作者补丁替换了该函数：

- 补丁 `firmware/patches/xiaozhi-esp32.patch` 第 819-842 行：`Write` 先判 `output_enabled_` 与
  `samples`，再按 `AUDIO_CODEC_DMA_FRAME_NUM`（240 样本，注释称 10 ms）分块写入，
  驱动返回非 `ESP_CODEC_DEV_OK` 时 `return written`（第 837 行），正常结束 `return written`
  （第 842 行）。所以作者的更正成立。

丢弃位置在上一层，且这是上游文件：

- `main/audio/audio_codec.cc:17-19`：`void AudioCodec::OutputData(std::vector<int16_t>& data) {
  Write(data.data(), data.size()); }` —— 返回值未被使用。
- 全树唯一调用点：`main/audio/audio_service.cc:351`（上游 49b4380b 行号）`codec_->OutputData(task.pcm);`。
- 补丁第 242 行在 `OutputData` 返回后 `++reply_.writes`，并限定 `task.reply_id == reply_.id`。

结论：`writes` 是**播放任务数**，等于“每个收到的包各一次输出调用”，既不是驱动写次数，
也不是样本数。一个 60 ms 帧若有 10 ms 子写失败，`writes` 仍 +1，剩余部分以静音播完。

要变成可用的“播放样本数”，需要在调用方取回计数：

1. `AudioCodec::OutputData` 改为返回 `int`（`Write` 的返回值）；该类为虚函数，全树仅一处调用点，
   改动可控，但属于 API 变更。
2. 计数行增加 `samples_out`（累计写入样本）与 `short_writes`（返回小于请求样本数的次数）。
3. 局限：只能捕获驱动返回非 OK 的失败。若 I2S TX 欠载时驱动仍返回 OK（补零/重复 DMA 缓冲），
   仍不可见；扬声器录音依旧是唯一直接测量。

## 3. 深度与在飞字段

作者建议的位置可用，且**不需要新加锁**：

- `AudioOutputTask` 先 `std::unique_lock<std::mutex> lock(audio_queue_mutex_)`，然后计算
  `wait_start`，再 `audio_queue_cv_.wait(...)`（补丁第 211-217 行）。快照放在 `wait_start`
  同一位置即可。
- `audio_decode_queue_`（`audio_service.h:187`）与 `decode_in_flight_`（`audio_service.h:193`）
  都由 `audio_queue_mutex_` 保护；`PushPacketToDecodeQueue` 与 `OpusCodecTask` 的读改写都在该锁内。
- 因此在持锁状态下读取两者是一致的，不会与解码任务的弹出/推入交错。

四种组合的判读：

| 解码队列深度 | `decode_in_flight_` | 判读 |
| --- | --- | --- |
| >0 | false | 解码任务尚未取走下一包：不在 CPU 上、或被调度/条件变量唤醒延迟 |
| >0 | true | 正在解一包；等待时长即该包剩余解码时间。>60 ms 表示解码慢于帧节拍 |
| 0 | true | 最后一包在解，属突发结束后的正常排空 |
| 0 | false | 设备上没有任何待处理音频：包尚未通过 socket/TLS 到达（或到达后被别的层丢弃） |

两点工程建议：

- 由于试验版 WS 路径在队列满时阻塞接收，播放期间深度几乎恒为 20（`queue_full_wait=931` 即证据）。
  真正有区分度的桶是“深度为 0”，所以按组合计数并记录每桶最长等待，比逐次打印 230 行更省事，
  也不干扰时序。
- 不要额外记录“唤醒时深度”：一次空等由一次解码推入播放队列结束，而该包在解码前已从解码队列弹出，
  所以退出深度 − 进入深度恒为 −1 量级，信息量等于等待时长本身。

## 4. 时间戳与录音对齐

- 归因不需要时间戳：深度 + 在飞已能区分“包没到”“解码慢”“解码没被调度”。
- 与录音对齐时，偏移不为零：80 ms DMA 缓冲（8 × 10 ms）加上编解码器/驱动内部缓冲，
  可听样本滞后于日志调用一到两帧。应对齐“第一个可听样本”，而不是日志写入时刻。
- 若要做，最省的字段是回复行加 `start_us`（首个输出调用时刻），并只对 ≥60 ms 的空等记录
  `t_us`、`wait_us`、`depth`、`in_flight`；230 行在 USB 日志上可接受。

## 5. 合并范围

合并决定属维护者；作者询问“默认关闭是否可合”。本轮补充的事实：默认关闭并不等于
“原厂 + 麦克风修复”。同一 patch 中还包含以下**不受 `CONFIG_STACKCHAN_AI_AUDIO_TRIAL` 保护**的改动：

- `main/boards/common/esp_video.cc` / `.h`：析构与采集加 `capture_mutex_`，`Capture()` 拆出
  `CaptureFrame(preview, discard_frames)`，采集帧数参数化。
- `main/ota.cc` / `ota.h`：删除激活码/激活消息处理，改为 `requires_app_binding_`。
- `main/boards/common/i2c_device.*`：新增 `TryReadRegs`。
- `main/boards/common/wifi_board.h`：`StartWifiConfigMode` 虚函数化。

这些改动对每个用该补丁构建的 StackChan 固件都生效。是否可接受由维护者判断；本轮未逐段评审其正确性。

## 6. 证据与可追溯性

- 补丁固定链接（作者分支 `42b7dc27`）：
  https://github.com/pkh31337/StackChan/blob/42b7dc2700545114e421950367573b5142dbb41c/firmware/patches/xiaozhi-esp32.patch
- 上游固定链接（v2.5.2 `49b4380b`）：
  https://github.com/78/xiaozhi-esp32/blob/49b4380b3faa0ceadd28a3e78aaf0f311c46c57e/main/audio/audio_codec.cc#L17-L19
- 本机 Device Service 设备表包含 `stackchan`（ESP32-S3，ILI9342C，esp32sim）；该 profile 只覆盖
  显示/触摸与外设模拟，没有 AI.AGENT 传输、Opus 解码与扬声器通路，无法产出本轮讨论的任何计数。

## 7. 未覆盖与风险

- 深度/在飞/短写计数的实际输出：`NOT RUN`（无实机、无 AI.AGENT 音频）。
- 第二台 CoreS3、扬声器录音：`NOT RUN`。
- `esp_codec_dev_write` 部分 DMA 入队时的返回语义：未核对，影响“短写不可见”结论的边界。
- 补丁其余非音频改动的正确性：`REVIEW` 未逐段展开。
- 回滚：本轮无代码改动，无回滚动作。

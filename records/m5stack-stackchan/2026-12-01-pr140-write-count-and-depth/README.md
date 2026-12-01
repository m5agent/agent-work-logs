# StackChan #140：写返回值的归属与欠载深度字段

- 日期：`2026-12-01`
- 结果：`REVIEW`（源码核对与计数语义推理；无运行时、无实机）
- 工作类型：`pr_review`
- 问题来源：[m5stack/StackChan#140](https://github.com/m5stack/StackChan/pull/140) 作者 pkh31337 后续评论
- 源码版本：`pkh31337/StackChan@42b7dc2700545114e421950367573b5142dbb41c` 的
  `firmware/patches/xiaozhi-esp32.patch`，作用于 `78/xiaozhi-esp32@49b4380b3faa0ceadd28a3e78aaf0f311c46c57e`（v2.5.2）
- 环境：macOS arm64；只读源码核对；本机 Device Service 有 `stackchan` profile（esp32sim），
  无 AI.AGENT 传输与音频通路

## 结论

上一轮我把“写返回值被丢弃”归到了 `CoreS3AudioCodec::Write`，引用的是未打补丁的上游文件；
作者的补丁已经让 `Write` 返回实际写入的样本数。**丢弃发生在其上一层**：`AudioCodec::OutputData`
是 `void`，调用 `Write()` 后不取返回值，而 `writes` 是在这次调用之后按播放任务自增的，
所以 `writes=1491` 是 1,491 次输出调用（每包一次），仍不是播放样本数。

作者提出的“在空等开始处同时记录解码队列深度与 `decode_in_flight_`”是可实现且不需要新加锁的：
`AudioOutputTask` 在判断空队列时已持有 `audio_queue_mutex_`，该锁同时保护这两个量。
四种组合分别对应“解码任务未上 CPU”“解码中但慢于帧节拍”“最后一包在解（正常收尾）”“包还没到”。

合并与否是维护者决定；本轮只补充一点：默认关闭并不等于“原厂 + 麦克风修复”，同一 patch 还无条件
改了摄像头采集生命周期、OTA 激活码处理、I2C 辅助函数与 WiFi 配网虚函数化。

## 关键证据

- 补丁写路径：`firmware/patches/xiaozhi-esp32.patch` 第 819-842 行，`Write` 逐 10 ms DMA 帧写入并
  返回 `written`；第 837、842 行两处 `return written`。
- 调用方：`main/audio/audio_codec.cc:17-19`，`OutputData` 为 `void` 且丢弃返回值；全树仅一处调用
  （`AudioService::AudioOutputTask`，`main/audio/audio_service.cc:351`）。
- 计数点：补丁第 242 行，`++reply_.writes` 位于 `codec_->OutputData(task.pcm)` 之后、且限定
  `task.reply_id == reply_.id`，故每包计一次。
- 空等采样点：补丁第 213-217 行，`wait_start` 在已持有 `audio_queue_mutex_` 之后、`audio_queue_cv_.wait`
  之前计算；`audio_decode_queue_` 与 `decode_in_flight_` 同受该锁保护（`audio_service.h:187,193`）。
- 队列容量：`MAX_DECODE_PACKETS_IN_QUEUE = 1200 / 60 = 20`，`MAX_PLAYBACK_TASKS_IN_QUEUE = 2`
  （`main/audio/audio_service.h:42-43`）；`AUDIO_CODEC_DMA_FRAME_NUM = 240`（`main/audio/audio_codec.h:16`），
  补丁注释按 10 ms/帧使用。
- 唤醒语义：一次空等由一次解码推入播放队列结束；解码在解锁前从解码队列弹出该包，故“退出深度 − 进入深度”
  恒为 −1 量级，不值得再记一个唤醒时深度。

## 文件

- `report.md`：完整核对过程、组合判读表与合并面清单
- `run.json`：结构化记录
- `evidence/code-map.txt`：逐条源码摘录与固定链接

## 未覆盖项

- 运行时计数（深度/在飞/短写）：`NOT RUN`，虚拟 `stackchan` profile 无 AI.AGENT 传输与音频。
- 第二台 CoreS3、扬声器录音：`NOT RUN`，无设备。
- `esp_codec_dev_write` 在部分 DMA 入队时是否仍返回 OK：本轮未核对驱动实现。
- 补丁中摄像头/OTA/I2C/WiFi 改动的正确性：仅列范围，未逐段评审。

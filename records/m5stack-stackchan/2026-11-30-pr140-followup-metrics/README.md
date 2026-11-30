# StackChan #140 追问：三条音频丢失计数的可得性

- 日期：`2026-11-30`
- 结果：`REVIEW`（仅源码核对；任何计数、第二台 A/B、打断/重连实测均 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：[m5stack/StackChan#140](https://github.com/m5stack/StackChan/pull/140) 维护者追问
  （per-reply 计数、第二台实机 A/B、打断与重连）
- 源码版本：`78/xiaozhi-esp32` `49b4380b`（v2.5.2，StackChan 1.6.2 的依赖 pin）
- 环境：只读源码；本机无 StackChan/CoreS3 实机；虚拟 StackChan 无 AI.AGENT 音频链路

## 结论

维护者要的三条 per-reply 计数里，只有“接收序号缺口”在当前固件中已经可数，且只在 MQTT
路径上；解码队列丢包和播放欠载都没有任何计数或日志。试验版把 WS 路径改成等待而不是丢弃，
因此“解码队列丢包”在两个 A/B 组之间不可比——试验组按构造恒为 0。另外 WS 二进制帧不带
序号，试验组的序号缺口指标无定义。

给回复的结论：本机无法产出这三组数据或第二台 A/B，只能给出计数位置、缺失项和测量方法。

## 关键证据

- MQTT：UDP 音频回调按包打印 `Received duplicate/old audio sequence` 与
  `Received audio packet with wrong sequence: N, expected: M`；`remote_sequence_` 在音频通道
  打开时归零，所以按“通道打开→关闭”区间计数即为一条回复的缺口数，跳过量 = N − expected。
- WS：`BinaryProtocol2` 为 version/type/reserved/timestamp/payload_size，`BinaryProtocol3` 为
  type/reserved/payload_size，均无序号字段 → 缺口指标只在 MQTT 有定义。
- 解码队列：`PushPacketToDecodeQueue` 满时返回 false；MQTT 调用点忽略返回值；
  `DebugStatistics` 只有 input/decode/encode/playback 与 encode_drop 计数，无 decode drop。
  试验版 WS 传 `wait=true`，满时阻塞而非丢弃。
- 播放欠载：`CoreS3AudioCodec::Write` 调 `esp_codec_dev_write` 并丢弃返回值；I2S TX 欠载表现
  为 DMA 重复/补零，不经写接口上报。可用的替代信号是 `AudioOutputTask` 在输出开启时等待空
  播放队列的时长。
- 打断语义（沿用 2026-11-28 记录）：等待谓词含 service_stopped_ 与 playback_generation_；
  `Stop()` 与 `ResetDecoder()` 在持 `audio_queue_mutex_` 时递增 generation 并 `notify_all()`。
- 打断延迟风险：等待发生在唯一的 WS 接收回调里，排在其后的 JSON 控制帧（如 abort）要等前面
  的音频包逐个让位；解码队列满 20 包、每包 60 ms 时最坏约 1.2 s 才看到 abort。

## 文件

- `report.md`：完整核对过程、位置与对 A/B 设计的影响
- `run.json`：结构化记录
- `evidence/counter-map.txt`：逐条源码摘录与永久链接（49b4380b）

## 未覆盖项

- 三条 per-reply 计数：`NOT RUN`（无实机、无 AI.AGENT 音频）
- 第二台 StackChan 的 A/B：`NOT RUN`（无可用设备）
- 打断、唤醒、重连的真实时序与延迟：`NOT RUN`（仅源码语义）
- 虚拟设备本轮未重跑；引用 2026-11-28 的启动与 codec 初始化结果

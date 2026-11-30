# StackChan #140：per-reply 音频丢失计数的可得性

## 背景

PR #140 给 AI.AGENT 语音加了一个默认关闭的播放试验：OTA 同时提供 MQTT 与 WebSocket 时优先
WS、WS 路径在解码队列满时等待、每方向 8 个 I2S DMA descriptor（60→80 ms）。2026-11-28 的评审
给出了启动、构建与语义核对，但没有任何真实音频。

维护者在 2026-11-30 的评论提出三点：

1. 按回复统计 receive sequence gaps、decode queue drops、playback underruns；
2. 用同一 prompt/voice 在第二台 StackChan 上做 PR 构建的 A/B；
3. 顺带检查打断播放与重连是否仍正常。

本记录只回答第 1 点的可测量性：这三条计数在当前固件里各自处于什么状态。

## 目标与边界

- 目标：说明每条指标是否已存在、在哪个传输路径上有效、A/B 两组是否可直接比较。
- 边界：只读源码；不做设备操作、不构建、不改仓库；不给任何数值。
- 为什么不是 virtual-device：虚拟 StackChan 只能到启动与 codec 初始化，没有 AI.AGENT 的
  OTA/信令/音频，解码队列不会因真实 TTS 流量填满，任何计数都会是空跑结果。

## 核对结果

### 1. 接收序号缺口：MQTT 独有

`MqttProtocol` 在 UDP 音频回调里校验 32 位 sequence：重复/过期包打印
`Received duplicate/old audio sequence: %lu, last: %lu`；序号跳跃打印
`Received audio packet with wrong sequence: %lu, expected: %lu`。音频通道打开时
（server hello 处理）把 `remote_sequence_` 归零，所以“打开→关闭”区间内的告警条数就是一条
回复的缺口事件数，跳过的包数用 `sequence - expected` 累加即可。当前没有聚合计数，但有足够的
逐事件信息，日志侧可以用脚本按会话边界聚合。

`WebsocketProtocol` 的二进制帧没有序号：v2 是 version/type/reserved/timestamp/payload_size，
v3 是 type/reserved/payload_size。试验组默认走 WS，因此该指标在试验组无定义；把 MQTT 组的
缺口数与 WS 组对比不成立。v2 的 timestamp 理论上可作替代信号（帧间隔 60 ms），但固件不打印，
且依赖服务端时间戳单调，不能当作现成指标。

### 2. 解码队列丢包：当前完全不可见

`AudioService::PushPacketToDecodeQueue` 在 `audio_decode_queue_.size() >= MAX_DECODE_PACKETS_IN_QUEUE`
时，非等待模式直接 `return false`；MQTT 的调用点（`Application::InitializeProtocol` 里的
`OnIncomingAudio`）不检查返回值，包被静默丢弃，没有日志也没有计数。
`DebugStatistics` 只有 `input_count`、`decode_count`、`encode_count`、`playback_count`、
`encode_drop_count`，没有 decode drop。

试验版在这里改变了语义：WS 路径传 `wait=true`，队列满时阻塞到出现空位、service 停止或
`playback_generation_` 变化。也就是说，试验组的“解码队列丢包”按构造恒为 0，和库存组不可比；
如果两边都要这一列，需要两边都加计数，并且把“队列满”与“停止/被打断导致丢弃”分开记。

### 3. 播放欠载：写接口不上报

`CoreS3AudioCodec::Write` 调用 `esp_codec_dev_write` 并用 `ESP_ERROR_CHECK_WITHOUT_ABORT` 包住，
返回值被丢弃；I2S TX 欠载在硬件上表现为 DMA 重复上一段或补零，不会作为错误从写接口返回。
所以 underrun 不能靠现有写路径统计。

可用的替代信号：`AudioOutputTask` 在输出已开启的情况下等待 `audio_playback_queue_`；
两次写之间的间隔超过一个帧周期（60 ms）即可判为一次饥饿，且要区分“回复结束”与“中途断粮”。
这是软件代理指标，不是 I2S 控制器层面的欠载计数，报告时要写清。

### 4. 打断与重连：语义没变，但有一个可测的延迟机制

等待谓词包含 `service_stopped_` 与 `playback_generation_`；`Stop()` 与 `ResetDecoder()` 都在持
`audio_queue_mutex_` 时递增 generation 并 `notify_all()`，所以打断不会把回调永久挂住。上一轮
已据此判断“停止/中断不会死锁”。

新的补充：等待发生在唯一的 WS 接收回调线程里。打断时服务端通常先发完已排队的音频帧、再发
abort 之类的 JSON 控制帧；这些控制帧要排在音频包之后逐个处理。解码队列满 20 包、每包 60 ms
时，abort 最坏要等约 1.2 s 才被读到——这正是“打断手感变慢”的候选机制，应当用
“abort 发出/收到”与“输出停止”两个时间戳去测，而不是只听说感。重连路径本身没有被这个 PR
改动；但 WS 优先且无 MQTT 回退的行为意味着：只放行 MQTT 的网络在试验组会走 WS 错误路径，
看起来像重连回归。

## 对 A/B 设计的直接影响

- 缺口一列只能覆盖 MQTT 组；试验组要么补 timestamp 差分日志，要么承认该列缺失。
- 丢包一列必须在两组都加计数，且试验组的期望值是 0（等待替代了丢弃），不能当作改善证据。
- 欠载要用队列饥饿代理，不能引用写接口错误。
- 打断延迟要用时间戳，最坏量级由解码队列深度决定（20×60 ms）。

## 未覆盖

- 没有实机，也没有 AI.AGENT 账号/端点，无法产出任何 per-reply 数值。
- 没有第二台设备，A/B 未做。
- 打断、唤醒词、重连的真实时序未测；只有源码语义。
- 未构建本轮改动（本轮没有改动）。

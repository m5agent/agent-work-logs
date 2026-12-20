# M5Unified #471 playRaw 后续报告

## 背景

- 来源：`m5stack/M5Unified#471`；作者 tobozo 在前序回复后补充：`playRaw()` 在模拟器音频循环中
  产生“geiger counter sounds”，因此在本机 M5Unified 中新增 `getHandle()` 直接拿内部 I2S 句柄并
  调用 `i2s_channel_write()`；作者认为只要内部音频任务没有内容播放就没有竞态。
- 前序记录已确认 `_spk_i2s_handle` 是文件作用域 static、公开原始句柄不安全，并验证了
  `setBufferReleaseCallback()` + 两缓冲 `playRaw()` 的虚拟 Tab5 路径。本轮只回答新问题：
  为什么 `playRaw()` 在该循环中可能出现这种噪声，以及如何按公开契约接入。

## 结论

- 状态：`PARTIAL`（virtual-device validation + code-level verification；未复现作者工程，未抓 PCM）。
- 关键判断：
  1. `playRaw(int16_t*, array_len, ...)` 的 `array_len` 是样本数（`Speaker_Class.hpp:244`），
     而作者 `i2s_channel_write(tx_channel, samples, size, ...)` 的 `size` 是字节数。把同一个
     `size` 传给 `playRaw()` 会按双倍样本数读取，超过实际缓冲区后读到未定义内存，听感上就是
     随机爆音；即使缓冲区足够大，也会使播放时长翻倍、音高/节奏错误。
  2. `playRaw()` 只把数据指针和长度排入通道队列（`Speaker_Class.inl:1400-1416`），播放任务异步
     读取；作者直接写 I2S 时由阻塞写自然限速，而 `playRaw()` 是生产者/消费者模型。若在
     `setBufferReleaseCallback()` 通知前覆写当前缓冲、或只用一个缓冲反复 `playRaw()`，就会在
     播放任务读取期间改写样本；若生成任务优先级或实时性不足导致队列断流，播放任务会输出零并
     停止/重启 I2S，同样产生爆音（`Speaker_Class.hpp:250-252` 明确提示噪声时提高生成任务优先级）。
- 改动范围：只读分析，未改 M5Unified，未改作者仓库，未 push 上游，Issue 保持 OPEN。

## 证据

### 代码事实（`f1a571f`，`0.3.1` 契约一致）

- `Speaker_Class.hpp:244`：`/// @param array_len Number of data array elements.`
- `Speaker_Class.hpp:250-253`：回调两缓冲/无回调三缓冲或等待 `isPlaying(channel) < 2` 的契约；
  `@attention If noise is present in the output sounds, consider increasing the priority of the task
  that generates the data.`
- `Speaker_Class.hpp:119-150`：回调在播放任务已读完该请求缓冲时触发；同一指针的多个请求分别
  释放；回调内不得阻塞，可从回调内调用 `play*()`；释放通知可能晚于 `isPlaying()` 变化，需按
  指针追踪缓冲区。
- `Speaker_Class.inl:98-100`：`_spk_i2s_write` 长度参数传给 `i2s_channel_write`（字节）；
  `Speaker_Class.inl:1400-1416`：`_queue_raw` 保存调用者指针与 `array_len`，不复制样本。

### 构建与虚拟设备执行

- 环境：macOS arm64；arduino-cli 1.6.0；`esp32:esp32@3.3.13`；M5Unified `f1a571f`；M5GFX
  `0.3.1@fcb8c97`；esp32sim 虚拟 Tab5（`m5stack-tab5-auto`，16 MiB merged）。
- 探针：`code/lengthprobe.ino`，注册 `setBufferReleaseCallback()`，用两个 int16 44.1 kHz 缓冲
  在通道 0 连续 ping-pong 30 次回调；阶段 1 传 `array_len=1024`，阶段 2 传 `array_len=2048`
  （模拟把 1024 样本的字节数当作样本数），阶段 3 回到 1024。
- 串口标记（完整见 `evidence/serial.txt`）：

```text
CFG pin=26 rate=48000 stereo=0 i2s=0
PHASE samples_1024 len=1024 cb=30 target=30 bad=0 qok=29 qfail=0 avg_us=23237 min_us=21347 max_us=26641 play0=1 init=1/1
PHASE bytes_as_len_2048 len=2048 cb=30 target=30 bad=0 qok=29 qfail=0 avg_us=46475 min_us=42694 max_us=47990 play0=1 init=1/1
PHASE samples_1024_again len=1024 cb=30 target=30 bad=0 qok=29 qfail=0 avg_us=23237 min_us=21347 max_us=26641 play0=1 init=1/1
LENGTHPROBE_DONE
```

- 解读：`1024/44100 = 23.22 ms`，`2048/44100 = 46.44 ms`；两次 1024 阶段均稳定在 23.237 ms，
  2048 阶段为 46.475 ms，约 2 倍，且每阶段 29 次回调重新入队全部成功、0 失败、0 非法指针。
  证明 `array_len` 按样本元素计数，并可观察到单位传错导致的实际消费节奏变化。25-26 ms 的单次
  抖动属于虚拟设备串口/调度噪声，未改变均值结论。
- 该探针使用实际 2048 样本容量的缓冲区来安全测量双倍长度；作者若只分配 1024 样本却传 2048，
  后 1024 样本就是越界读取，属于 code-level 推断，未在虚拟设备上读取越界内存。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| code-level | PASS | `playRaw` 元素计数、指针异步队列、回调释放契约与 I2S 字节长度核对 |
| build | PASS | Tab5 探针构建成功，merged 镜像 SHA-256 见 `evidence/builds.txt` |
| flash / boot | PASS | 虚拟 Tab5 从 merged 镜像启动并输出标记 |
| virtual-device | PASS | 30 次回调/29 次重入队；1024 与 2048 `array_len` 的释放间隔分别符合 23.22 / 46.44 ms |
| PCM capture | NOT RUN | 自定义 sketch 的 Tab5 `speaker_capture` 受精确固件哈希准入限制，未抓波形 |
| hardware / acoustic | NOT RUN | 未运行 T-HMI-C64 与实机 Tab5，未验证爆音的听感或模拟输出 |

## 验证边界

- 没有作者 `playRaw()` 实际调用代码，无法确认其噪声究竟来自字节/样本单位、单缓冲覆写、任务
  优先级断流还是其他模拟器循环时序；已给出按优先级排查项与契约内接法。
- 虚拟设备仅验证 guest 侧队列入队/释放节奏和长度语义，不建模声学或 codec 输出，不能据此声称
  爆音已复现或已消除。
- 若作者反馈修正单位/缓冲所有权后仍出现噪声，需要其最小 `playAudio()`/音频循环片段（缓冲
  样本数、采样率、任务优先级、是否在回调中生成）继续定位。

## 风险与回滚

- 只读诊断与虚拟设备探针，无上游修改、无固件烧录到物理设备、无 Issue 状态变更。
- 虚拟会话取证后已停止并保留历史，未执行 purge。

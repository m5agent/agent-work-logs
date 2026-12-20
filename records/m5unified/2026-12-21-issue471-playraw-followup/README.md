# M5Unified #471 playRaw 后续：回调流式路径与长度单位

- 日期：`2026-12-21`
- 结果：`PARTIAL`（virtual-device validation + code-level verification；PCM/声学与 T-HMI-C64 实测 NOT RUN）
- 工作类型：`issue`
- 问题来源：[m5stack/M5Unified#471](https://github.com/m5stack/M5Unified/issues/471)
- 源码版本：`m5stack/M5Unified@f1a571ffcd63816153c429d3d3711f63ff7e9334`（develop）；已发布 `0.3.1`（`fb20bf98cf`）契约一致
- 环境：macOS arm64；arduino-cli 1.6.0；`esp32:esp32@3.3.13`；esp32sim 虚拟 Tab5（16 MiB Flash）；M5GFX `0.3.1@fcb8c97`
- 前序记录：[2026-12-21 issue #471 Speaker `_spk_i2s_handle`](../2026-12-21-issue471-speaker-i2s-handle/README.md)

## 结论

作者报告 `playRaw()` 在模拟器音频循环中产生“盖革计数器”样爆音，并改用本地暴露的内部 I2S 句柄直接
`i2s_channel_write()`。本轮只读分诊未运行 T-HMI-C64 实际工程，因此不能声称复现了该声音；源码与
虚拟 Tab5 行为表明，回调 `playRaw()` 路径本身可持续按 44.1 kHz 消费节奏运行，爆音应先排查两个
最常见的异步契约问题：

1. **长度单位**：`playRaw(int16_t*, size_t array_len, ...)` 的 `array_len` 是样本元素个数，而
   作者直接调用 `i2s_channel_write(..., size, ...)` 的 `size` 是字节数。若把同一个 `size` 传给
   `playRaw()`，会播放两倍样本并读出缓冲末尾；虚拟 Tab5 上同一 1024 样本缓冲区以 1024 调用时
   回调间隔均值 23,237 µs，以 2048 调用时为 46,475 µs（44.1 kHz 期望 23.22 / 46.44 ms）。
2. **缓冲区所有权**：`playRaw()` 保存指针而不拷贝数据；在 `setBufferReleaseCallback()` 报告该请求
   释放前覆写或复用缓冲区，会与播放任务读取交错并产生爆音。回调契约要求两缓冲交替、按指针
   追踪释放，或不用回调时使用三缓冲/等待 `isPlaying(channel) < 2`；若生成线程不能及时补齐，应
   提高生成任务优先级（文档明确提示噪声时可提高生成任务优先级），而不是在回调里做长耗时生成。

**公开证据引用**：前序记录 commit 与本 follow-up 记录均位于公开仓库 `records/m5unified/`。

## 关键证据

- 代码：`Speaker_Class.hpp:244`（`array_len` 是元素个数）、`:250-253`（两缓冲/回调/噪声优先级
  说明）、`:119-150`（`setBufferReleaseCallback` 指针释放契约）；`Speaker_Class.inl:1400-1416`
  （只保存指针）、`:98-100`（I2S 写入长度按字节）。
- 构建：探针 `code/lengthprobe.ino` 为 Tab5 构建成功，merged 16 MiB 镜像 SHA-256
  `b15612d653bb069343b12387dfe16547c1b133f6b805d6fb818f3a7fa6bcb38d`。
- 虚拟设备：Tab5 esp32sim 上 30 次回调/29 次重入队，两种 `array_len` 的释放间隔与
  1024/44100 及 2048/44100 理论值一致；`bad=0, qfail=0`。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `code/lengthprobe.ino`：长度契约与回调节奏虚拟设备探针
- `evidence/serial.txt`：虚拟 Tab5 串口日志
- `evidence/builds.txt`：构建环境、产物哈希与串口标记
- `evidence/source-facts.txt`：源码位置摘录
- `evidence/issue-thread.md`：新评论快照
- `evidence/reply.md`：已发布回复原文

## 未覆盖项

- T-HMI-C64 实际工程与作者 `playAudio()`/`playRaw()` 调用代码：`NOT RUN`。
- 虚拟 Tab5 的 PCM 抓取与声学输出：`NOT RUN`；自定义 sketch 的 `speaker_capture` 受准入哈希限制，
  本轮只验证 guest 侧回调节奏与长度语义，不声明音质或实际爆音复现。

## 已发布回复

- <https://github.com/m5stack/M5Unified/issues/471#issuecomment-7895137289>（1 条，英文；只回答本次 `playRaw()` 噪声新增问题；Issue 仍 `OPEN`，未关闭、未 push 上游、未改他人仓库）
- 回复中引用的公开记录：commit `dfc0aa7cdbfcb1be816abefc51e3c18a528e68e5`；回复原文见 `evidence/reply.md`

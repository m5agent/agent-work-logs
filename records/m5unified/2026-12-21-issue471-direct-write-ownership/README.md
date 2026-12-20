# M5Unified #471 第三轮：直接 `i2s_channel_write` 的所有权与生命周期

- 日期：`2026-12-21`
- 结果：`REVIEW`（code-level verification；本轮虚拟设备与实机 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：[m5stack/M5Unified#471](https://github.com/m5stack/M5Unified/issues/471)
- 源码版本：`m5stack/M5Unified@f1a571ffcd63816153c429d3d3711f63ff7e9334`（develop）
- 前序记录：
  - [2026-12-21 issue #471 Speaker `_spk_i2s_handle`](../2026-12-21-issue471-speaker-i2s-handle/README.md)
  - [2026-12-21 issue #471 playRaw follow-up](../2026-12-21-issue471-playraw-followup/README.md)

## 结论

作者追问直接 `i2s_channel_write()` 已能工作为何还要双缓冲与任务优先级管理。答复：在单一独占写入者
前提下，直接写路径不需要应用层双缓冲，也不需要内部播放任务优先级；阻塞写与 ESP-IDF 驱动 DMA 环形
缓冲负责节奏。前序双缓冲/回调/优先级建议仅适用于异步 `playRaw()` 队列。阻碍裸 `getHandle()` 的是
通道所有权与生命周期：`begin()` 异步启动的 `spk_task` 会先写 `dma_buf_count + 1` 个零/保持电平
缓冲，后续任何 `playRaw()/tone()/playWav()` 继续写通道；`end()` 删除通道、下一次 `begin()` 重建。
建议上游提供显式独占/直接写契约或公开同步 `writeRaw()`，而不是裸句柄。作者本地补丁期间需保持独占，
写入时不得调用 play*/`end()`，每次 `begin()`/重初始化后重新取句柄。

## 关键证据

- 代码：`Speaker_Class.inl:87-108`（static 句柄、内部写入、删除）、`:216-221`（DMA 配置与通道
  重建）、`:652-681` / `:694`（启动零填充后等待）、`:1071-1078`（播放任务写数据）、
  `:1145-1167`（异步创建任务）、`:1200-1235`（end 停任务删通道）；`Speaker_Class.hpp:119-150`
  （回调/双缓冲契约仅针对异步 `playRaw()` 队列）。
- 前序虚拟设备验证仅覆盖 `playRaw()` 回调节奏，不适用于本轮直接写路径；本轮未做运行时复验。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/source-facts.txt`：源码位置摘录
- `evidence/issue-thread.md`：新评论快照
- `evidence/reply.md`：已发布回复原文

## 未覆盖项

- 本轮虚拟设备与实机验证 `NOT RUN`（Tab5 esp32sim profile 存在但未使用）。
- 启动零填充交错与删通道竞态为源码级分析，未在运行时观测失败。
- T-HMI-C64 实际工程与作者直接写循环 `NOT RUN`。

## 已发布回复

- <https://github.com/m5stack/M5Unified/issues/471#issuecomment-7895359708>（1 条，英文；只回答本次直接写入新增问题；Issue 仍 `OPEN`，未关闭、未 push 上游、未改他人仓库）
- 回复中引用的公开记录：commit `e268e29321770f694b3bcba823e46f5b46f45662`；回复原文见 `evidence/reply.md`

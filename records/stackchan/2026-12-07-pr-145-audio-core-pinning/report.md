# StackChan PR #145 复核报告

## 1. 背景与目标

`m5stack/StackChan#54` 报告 AI.AGENT 语音中途切断。作者 `serialx` 在 PR #145 中认为根因是 Opus 解码任务
被调度到 core 0，与优先级 8 的 `audio_input`（AFE feed 内做 AEC）争抢 CPU，而 core 1 仍有余量。
PR 通过 patch 文件把 `opus_codec` 与 `audio_afe`（AFE fetch：VAD / WakeNet）绑定到 core 1。

本次复核的目标是判断该改动在代码层面是否正确、是否有回归风险，并明确能给出的证据等级。不是复现作者
的听感或时延测量。

条目信息（`2026-12-07T03:20Z` 读取）：

- 标题：`fix(firmware): fix choppy AI.AGENT speech on CoreS3`
- 状态：OPEN，作者 `serialx`（`FIRST_TIME_CONTRIBUTOR`），0 评论、0 review、无 CI check
- base：`28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400`（main，v1.6.2）
- head：`9d7543d3b1048df52fd3485b09894e5fdedbc014`（作者于 `03:15:13Z` force-push；
  patch 内容与旧 head `3b26db0` 逐字节相同，sha256 `021a4af107124eee171c143b8fa4886f94b42b1ec123864a75c27c63fa27d3f1`）
- 改动：仅 `firmware/patches/xiaozhi-esp32.patch`，`+58/−0`

## 2. 改动内容

内层补丁对 `xiaozhi-esp32 v2.5.2` 的两处任务创建：

1. `main/audio/audio_service.cc`：`opus_codec` 从 `xTaskCreate(..., 2, ...)` 改为
   `xTaskCreatePinnedToCore(..., 2, ..., opus_codec_core)`，双核取 1，unicore 取 `tskNO_AFFINITY`。
2. `main/audio/engines/afe_audio_engine.cc`：`audio_afe` 从 `xTaskCreateStatic(..., 3, ...)` 改为
   `xTaskCreateStaticPinnedToCore(..., 3, ..., processing_task_core)`，核选择同上。

优先级、栈大小、任务入口与参数均未改。StackChan 侧补丁文件的其他段落未动。

## 3. 复核过程与证据

### 3.1 补丁应用（PASS）

在干净的 `78/xiaozhi-esp32` v2.5.2（`49b4380b…`）上执行：

```bash
git apply --check firmware/patches/xiaozhi-esp32.patch   # OK
git apply         firmware/patches/xiaozhi-esp32.patch   # OK
```

结果 13 个文件变化，其中 `audio_service.cc` 13 行变化、`afe_audio_engine.cc` 12 行变化；完整输出见
`evidence/patch-apply.txt`。补丁应用后，OPUS 段位于 `main/audio/audio_service.cc:163-179`，AFE 段位于
`main/audio/engines/afe_audio_engine.cc:222-237`。

### 3.2 FPU 绑核机制（PASS，源码级）

ESP-IDF 6.1 的 Xtensa port 在 `portasm.S` 的 `_frxt_coproc_exc_hook` 中写明：

```
/* CP operations are incompatible with unpinned tasks. Thus we pin the task
to the current running core. */
```

并把 `TCB.xCoreID` 写成当前核；`port.c:70` 的注释也说明 `offset_xCoreID` 用于“pin unpinned tasks that use the FPU”。
这证实了作者的前提：未绑定任务首次使用协处理器/FPU 时会被固定到当时所在的核，启动路径不同会导致落点不同。
证据见 `evidence/idf-fpu-pinning.txt`。

### 3.3 API 与 unicore 守卫（PASS）

- `xTaskCreateStaticPinnedToCore` 的 8 参数原型与调用一致（`task.h:517-524`）。
- 创建函数的断言为 `taskVALID_CORE_ID(xCoreID) || xCoreID == tskNO_AFFINITY`
  （`esp_additions/freertos_tasks_c_additions.h:161`），unicore 下传 `tskNO_AFFINITY` 合法。
- unicore 的 `prvInitialiseNewTask` 直接 `( void ) xCoreID`（`tasks.c:1122-1131`），核号被忽略，
  因此单核分支不会把任务错误地绑到不存在的 core 1。

### 3.4 放置前提与相邻路径（PASS，源码级）

- AFE 分支里 `audio_input` 已经由上游绑定到 core 0、priority 8（`audio_service.cc:125-133`），
  与作者测量到的“audio_input 占 core 0”一致。
- `audio_afe` 的任务优先级 3、`opus_codec` 2，均高于空闲任务且低于 `audio_input`；AFE fetch 可抢占解码，
  符合“唤醒词优先”的预期。
- `audio_output`（priority 4）仍未绑定；其路径 `AudioCodec::OutputData` → `CoreS3AudioCodec::Write` 是
  `int16_t` → `int32_t` → `esp_codec_dev_write` 的整数路径（`audio_codec.cc:17-19`、
  `cores3_audio_codec.cc:245` 起），不进入 FPU 钩子。只有以后在该任务加入浮点处理时才需要同样的绑定。

### 3.5 风险与作者边界

作者数据（单机，未独立复现）：launcher 路径 stall `245 → 7`（≥60 ms 的 stall `101 → 0`），
解码一帧 60 ms 音频的中位墙钟 `61 ms`（最差 221 ms），改后 core 1 播放时约 28% idle。
`#140` 的观测里曾出现“Opus 在 CPU 1、AFE fetch 未绑定”时的 12 次任务看门狗告警，本 PR 因此同时绑定两者；
作者本次未再看到看门狗告警。风险点仍是 core 1 余量中等，以及未测试回复打断和长回复（#140 的 92 s 故事）。
与 `#140` 的文本冲突是预期内的，两者改动面不重叠（#140 是可选 transport/buffer 试验）。

## 4. 结论

代码层面（补丁可应用、API 契约、FPU 机制、优先级/栈大小、相邻路径）未发现阻塞问题，改动范围最小，
并且保留了 unicore 行为。性能结论仍依赖作者的实机测量；本次没有独立硬件或虚拟设备复现。

## 5. 未覆盖项与后续

- 硬件 `NOT RUN`：无 CoreS3 / StackChan DUT 与 xiaozhi 会话。
- 虚拟设备 `NOT RUN`：`stackchan` profile 存在，但需要 live AI.AGENT 回复流和逐核 CPU 统计，
  profile 不能产生 Opus 解码负载，无法验证断续。
- 固件构建 `NOT RUN`：本机有 ESP-IDF 6.1，但未拉取 xiaozhi 依赖完整构建；作者已构建并实机测试。
- unicore 运行时 `NOT RUN`：只核对 IDF 单核代码路径。
- 若后续需要独立验证：在 CoreS3 StackChan 上分别用 base / PR 固件跑同一回复，采集解码队列深度、
  输出任务等待时长与 `uxTaskGetSystemState` 的 `xCoreID`，并记录听感；这属于硬件验证，不在本次范围内。

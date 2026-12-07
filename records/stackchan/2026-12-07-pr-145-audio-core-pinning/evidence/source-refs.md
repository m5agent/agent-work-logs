# 源码位置（应用 PR 补丁后的 xiaozhi-esp32 v2.5.2）

依赖：`78/xiaozhi-esp32` tag `v2.5.2`，commit `49b4380b3faa0ceadd28a3e78aaf0f311c46c57e`。
行号来自 `git apply` 应用 StackChan PR #145 的 `firmware/patches/xiaozhi-esp32.patch` 之后。

## 1. `main/audio/audio_service.cc`

| 行 | 内容 | 说明 |
| --- | --- | --- |
| 125 | `#if CONFIG_USE_AUDIO_PROCESSOR` | AFE 分支 |
| 127-133 | `xTaskCreatePinnedToCore(..., "audio_input", 2048 * 3, this, 8, ..., 0);` | 上游已把 `audio_input` 绑定 core 0，priority 8 |
| 163-179 | `/* Start the opus codec task */` … `xTaskCreatePinnedToCore(..., "opus_codec", 2048 * 12, this, 2, ..., opus_codec_core);` | 本 PR 改动；双核 core 1，unicore `tskNO_AFFINITY` |

关键片段：

```c
#if CONFIG_FREERTOS_UNICORE
    const BaseType_t opus_codec_core = tskNO_AFFINITY;
#else
    const BaseType_t opus_codec_core = 1;
#endif
    xTaskCreatePinnedToCore(
        ...
        "opus_codec", 2048 * 12, this, 2, &opus_codec_task_handle_, opus_codec_core);
```

## 2. `main/audio/engines/afe_audio_engine.cc`

| 行 | 内容 | 说明 |
| --- | --- | --- |
| 222-229 | 注释与 `#if CONFIG_FREERTOS_UNICORE` 分支 | 双核 core 1 |
| 230-237 | `xTaskCreateStaticPinnedToCore(..., "audio_afe", kProcessingTaskStackSize, this, 3, ..., processing_task_core);` | 本 PR 改动；priority 3、栈大小不变 |

关键片段：

```c
#if CONFIG_FREERTOS_UNICORE
    const BaseType_t processing_task_core = tskNO_AFFINITY;
#else
    const BaseType_t processing_task_core = 1;
#endif
    processing_task_ = xTaskCreateStaticPinnedToCore(
        ...
        "audio_afe", kProcessingTaskStackSize, this, 3, processing_task_stack_,
        processing_task_buffer_, processing_task_core);
```

## 3. 相关但未改的路径

| 位置 | 内容 | 说明 |
| --- | --- | --- |
| `main/audio/audio_service.cc:360` | `codec_->OutputData(task.pcm);` | `audio_output` 任务（priority 4，未绑定）调用的输出路径 |
| `main/audio/audio_codec.cc:17-19` | `AudioCodec::OutputData` → `Write(data.data(), data.size())` | 纯 `int16_t` 路径 |
| `main/boards/m5stack/core-s3/cores3_audio_codec.cc:245` | `CoreS3AudioCodec::Write(const int16_t* data, int samples)` | 整数展开为 `int32_t` 后 `esp_codec_dev_write`，无 FPU |

## 4. ESP-IDF 6.1

| 位置 | 内容 |
| --- | --- |
| `components/freertos/FreeRTOS-Kernel/portable/xtensa/portasm.S:748-756` | `_frxt_coproc_exc_hook`：未绑定任务首次 CP 异常时 `TCB.xCoreID = xCurCoreID` |
| `components/freertos/FreeRTOS-Kernel/portable/xtensa/port.c:68-71` | `offset_xCoreID` 注释：用于 pin 使用 FPU 的未绑定任务 |
| `components/freertos/FreeRTOS-Kernel/include/freertos/task.h:517-524` | `xTaskCreateStaticPinnedToCore` 8 参数原型 |
| `components/freertos/esp_additions/freertos_tasks_c_additions.h:161` | 创建时允许 `tskNO_AFFINITY` |
| `components/freertos/FreeRTOS-Kernel/tasks.c:1122-1131` | unicore 下 `xCoreID` 被忽略 |

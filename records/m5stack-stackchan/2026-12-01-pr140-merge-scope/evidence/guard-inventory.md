# PR delta guard inventory

Source: `firmware/patches/xiaozhi-esp32.patch` at base `28b9f0c8` vs head `42b7dc27`.
Method: each patch file split on `diff --git`, section bytes hashed (see
`section-compare.txt`), then every added line in the changed sections checked
against the enclosing `#ifdef`.

| File | PR addition | Guard |
| --- | --- | --- |
| `main/application.cc` | `prefer_websocket` = `ota_->HasWebsocketConfig()`, else `constexpr false` | `CONFIG_STACKCHAN_AI_AUDIO_TRIAL` |
| `main/application.cc` | `PushPacketToDecodeQueue(std::move(packet), prefer_websocket)` (upstream default was `false`) | not guarded, identical value when trial off |
| `main/application.cc` | 5 `Begin/End/Abort/Observe` metrics call blocks | `CONFIG_STACKCHAN_AI_AUDIO_METRICS` |
| `main/audio/audio_service.cc` | include, `Stop()` end marker, output wait/`writes` counters, `reply_id` copy, queue counters, `BeginReplyMetrics`/`ObserveReplyPacket`/`EndReplyMetrics`/`LogReplyMetricsLocked`, drain hook | `CONFIG_STACKCHAN_AI_AUDIO_METRICS` |
| `main/audio/audio_service.h` | metrics include, `AudioTask::reply_id`, 3 public methods, 3 private members | `CONFIG_STACKCHAN_AI_AUDIO_METRICS` |
| `main/protocols/protocol.h` | `#include "sdkconfig.h"` under `ESP_PLATFORM`; `missing_before` + `reply_id` fields | fields under `CONFIG_STACKCHAN_AI_AUDIO_METRICS` |
| `main/protocols/mqtt_protocol.cc` | `packet->missing_before = sequence - remote_sequence_ - 1` | `CONFIG_STACKCHAN_AI_AUDIO_METRICS` |
| `main/boards/m5stack/core-s3/cores3_audio_codec.cc` | `.dma_desc_num = 8` (else `AUDIO_CODEC_DMA_DESC_NUM`) | `CONFIG_STACKCHAN_AI_AUDIO_TRIAL` |
| `main/boards/m5stack/core-s3/cores3_audio_codec.cc` | `Read()` returns 0 when input disabled, `samples <= 0`, or `esp_codec_dev_read` != OK | **unguarded** |

Kconfig (`firmware/main/Kconfig.projbuild` at `42b7dc27`): both
`STACKCHAN_AI_AUDIO_TRIAL` and `STACKCHAN_AI_AUDIO_METRICS` are `default n`.

Result: with the trial off, the only unconditional behavioural change in the PR
delta is `Read()` no longer returning the requested sample count after a failed
read.

## Caller path of the unguarded change (upstream `49b4380b`)

- `main/audio/audio_codec.cc:17-19`: `InputData` -> `int samples = Read(...)`;
  returns true only when `samples > 0`.
- `main/audio/audio_service.cc:222-224`: `ReadAudioData` returns false when
  `InputData` returns false.
- `main/audio/audio_service.cc:322-323`: `AudioInputTask` falls through to
  `vTaskDelay(pdMS_TO_TICKS(10))`.
- `main/audio/audio_service.cc:228` (`last_input_time_`) is only refreshed on a
  successful read; `CheckAndUpdateAudioPowerState` (`:833`) therefore powers the
  input down after `AUDIO_POWER_TIMEOUT_MS` of consecutive failures, and the next
  `ReadAudioData` re-enables it.

# StickS3 runtime verification — task/artifact summary (2026-09-22)

Node: M5Stack StickS3 test slot (identifier withheld). All tasks ran through the internal
device test center; only task/artifact ids are kept for traceability.

## 1. M5GFX 0.2.30 + ESP-IDF v6.0.2, upstream `examples/Test/build_test`

| item | value |
| --- | --- |
| artifact | `fw-86a7050720fe4e1c` |
| artifact size / sha256 | 434,496 B / `5000f77e1b515925038b9d563f37096e110b5acda51e82d737033df2a73f3940` |
| firmware address | 0 |
| task | `task-6033fc02929a4503` |
| task state | `passed` |
| command sequence | `monitor_close` done → `flash` done → `monitor_open` done |
| serial check | `serial_expect` pattern `board_M5StickS3` matched at device ts 78,857,711 ms |
| matched text | `I (346) M5GFX: [Autodetect] board_M5StickS3` |

Note: this upstream example blocks CPU1 for ~5 s inside `setup()`, which trips the ESP-IDF
task watchdog once (`task_wdt ... loopTask`). It is a property of the example's blocking
draw loop, not of the library/IDF combination; the second scenario isolates that.

## 2. M5GFX 0.2.30 + ESP-IDF v6.0.2, minimal app (init → draw → yield)

| item | value |
| --- | --- |
| artifact | `fw-24a336a20c494fba` |
| artifact size / sha256 | 390,672 B / `2b26453207d10065b6cc57c84cf81fd3c18f89c1e87340fc801d868cbae873f5` |
| firmware address | 0 |
| task | `task-afb17ff19d3f4c98` |
| task state | `passed` |
| serial check | `serial_expect` pattern `M5GFX_DRAW_DONE` matched |
| init result | `M5GFX_INIT_OK=1 W=135 H=240` |
| draw result | `M5GFX_DRAW_DONE` |
| stability | `M5GFX_TICK=0` .. `M5GFX_TICK=37` (38 s, 1 Hz), 0 watchdog / panic / abort lines |

## 3. Restore of the pre-test firmware

| item | value |
| --- | --- |
| artifact flashed back | `fw-00498fd00ff84da1` (`uiflow2-sticks3-v2.5.3-fix3-38312aea.bin`, 8,384,512 B, sha256 `770f0b1c…`) |
| task | `task-fa81d1a7fc9b4e57` |
| task state | `passed` |
| serial check | `serial_expect` pattern `WiFi initialized` matched |
| node after finish | idle / allocatable / no current task; lease released |

The restored image is byte-identical to the image that was on the slot before this test, and it
carries the same NVS block (the NVS region contains the previously provisioned Wi-Fi settings),
so the slot's pre-test state — firmware *and* NVS — is back in place.

## Evidence formatting

The serial captures named `*serial.txt` are the device output with CRLF line endings and
trailing padding stripped; the payload text is otherwise unchanged. The minimal-app capture kept
running after the task window, so it contains ticks beyond the 38 s reported in the summary.

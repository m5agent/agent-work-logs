# M5Unified #481 — Board package 3.3.10 BLE init `ipc0` stack overflow

## Source

- Issue: [m5stack/M5Unified#481](https://github.com/m5stack/M5Unified/issues/481) (author `hsw`, OPEN).
- Title: "Board package 3.3.10: random BLE init crash (ipc0 stack overflow), fixed upstream – please update the core".
- Report: M5PaperColor (ESP32-S3), M5Unified/M5GFX 0.3.1, one crash in ~120 BLE starts;
  core dump in `btdm_intr_alloc` → `esp_intr_alloc` → `heap_caps_malloc` → `_frxt_int_enter`.
  Reporter measured free `ipc0` stack after one BLE start: 76/1024 bytes on `m5stack:esp32`
  3.3.10 vs 1188/2048 bytes on `esp32:esp32` 3.3.13.

## Conclusion

Confirmed (`virtual-device validation`, with code-level configuration verification).
The M5Stack board package 3.3.10/3.3.10-a ships ESP32-S3 libs with
`CONFIG_ESP_IPC_TASK_STACK_SIZE=1024`; a minimal `BLEDevice::init()` sketch leaves only
76 bytes of `ipc0` stack headroom on the virtual M5PaperColor profile. The same sketch on
Espressif 3.3.13 (2048-byte IPC stack) leaves 1184 bytes. Updating the board package to a
core containing the upstream fix is the correct resolution.

## Configuration facts

- Installed `m5stack:esp32 3.3.10-a` `tools/esp32s3-libs/3.3.10/*/include/sdkconfig.h`:
  `CONFIG_ESP_IPC_TASK_STACK_SIZE 1024` in `dio_opi`, `dio_qspi`, `opi_opi`, `qio_opi`, `qio_qspi`.
- Installed `esp32:esp32 3.3.13` `tools/esp32s3-libs/3.3.13/*/include/sdkconfig.h`:
  `CONFIG_ESP_IPC_TASK_STACK_SIZE 2048` in all five variants.
- [espressif/esp32-arduino-lib-builder#383](https://github.com/espressif/esp32-arduino-lib-builder/pull/383)
  "fix(ipc): Increase IPC task size to avoid crashes" merged 2026-07-08
  (commit `3ae1d8bc02bbcec653eeb233cc58bbb5c84c097a`).
- [espressif/esp32-arduino-lib-builder#386](https://github.com/espressif/esp32-arduino-lib-builder/pull/386)
  "Adjust IPC task stack size configuration" merged 2026-07-14.
- arduino-esp32 releases: 3.3.10 on 2026-06-05 (before fix), 3.3.11 on 2026-07-22 (first
  release after fix), 3.3.13 on 2026-11-17, 4.0.0 on 2026-11-19.
- M5Stack package index queried 2026-12-28 offers 3.3.10-a / 3.3.10 as latest ESP32 platforms.

## Reproduction

Probe source: [code/ble_ipc_probe.ino](code/ble_ipc_probe.ino). It prints
`CONFIG_ESP_IPC_TASK_STACK_SIZE`, calls `BLEDevice::init("probe")`, waits 500 ms, then prints
`uxTaskGetStackHighWaterMark(xTaskGetHandle("ipc0")) * sizeof(StackType_t)`.

Builds:

- `arduino-cli compile --fqbn m5stack:esp32:m5stack_papercolor --output-dir <out> <sketch>`
  (core `m5stack:esp32 3.3.10-a`, arduino-cli 1.6.0) → merged 16 MiB image SHA-256
  `eedadda68c07f1c4a4fe4123f44346c46f0aadf9acb40367fe2a5516df9cb951`.
- `arduino-cli compile --fqbn esp32:esp32:esp32s3:FlashSize=16M --output-dir <out2> <sketch>`
  (core `esp32:esp32 3.3.13`) → merged 16 MiB image SHA-256
  `fedc5bd2032edfa3548a016f2e20ce7e57c3d769de2e743956935770774e961f`.

Virtual device: local Device Service `papercolor` profile (`runtime=esp32sim`, runtime commit
`34bbe61f3d6f1f06a0e7b1b77314521205d61a97`, board `m5stack-papercolor`, 16 MiB flash,
8 MiB PSRAM). Both images were imported with compatibility `PASS`, each run in a fresh session,
serial captured, then stopped.

## Results

| Run | IPC stack config | `ipc0` free stack after `BLEDevice::init()` | Session |
| --- | --- | --- | --- |
| `m5stack:esp32 3.3.10-a` | 1024 | 76 bytes | `6303c86a6cb54b98a14ec44a6ac56916` |
| `esp32:esp32 3.3.13` | 2048 | 1184 bytes | `5c2b3b0749f047c1b5f330d3a1b327fc` |

Serial logs: [evidence/serial-m5stack-3.3.10.txt](evidence/serial-m5stack-3.3.10.txt),
[evidence/serial-esp32-3.3.13.txt](evidence/serial-esp32-3.3.13.txt).

## Verification layers

| Layer | Status | Basis |
| --- | --- | --- |
| code-level | PASS | sdkconfig.h values across installed packages; upstream PR/release timeline |
| build | PASS | minimal sketch compiled for both cores; both 16 MiB images imported |
| virtual-device | PASS | serial outputs match reporter's numbers (76 vs 1184 free bytes) |
| hardware | NOT RUN | no physical M5PaperColor; ~1-in-120 crash not stress-tested |
| issue state | NOT RUN | left OPEN; no close, no upstream push |

## Limits

- The reproduction measures headroom after one `BLEDevice::init()`; it does not rerun the
  intermittent interrupt-race crash. The config and headroom evidence explains the reported
  crash but does not quantify a crash probability.
- The 3.3.13 run uses the generic `esp32s3` Dev Module board definition because
  `m5stack_papercolor` is defined only in the M5Stack package; no board-specific peripheral
  was exercised.
- Board-package publication is maintainer action; this record contains read-only verification.

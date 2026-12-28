# M5Unified #481 — Board package 3.3.10 BLE init `ipc0` stack overflow

## Goal

Verify the report that the current M5Stack ESP32 Arduino board package (3.3.10 / 3.3.10-a)
ships ESP32-S3 prebuilt libraries with `CONFIG_ESP_IPC_TASK_STACK_SIZE=1024`, leaving almost
no free `ipc0` stack after `BLEDevice::init()`, and compare with Espressif `esp32:esp32` 3.3.13.

## Conclusion

`PASS` — virtual-device validation + code-level verification; physical hardware `NOT RUN`.

- The minimal probe built with `m5stack:esp32 3.3.10-a` prints
  `CONFIG_ESP_IPC_TASK_STACK_SIZE=1024` and `ipc0 free stack watermark=76 bytes` after
  `BLEDevice::init()` on the virtual `papercolor` profile.
- The same sketch built with `esp32:esp32 3.3.13` prints
  `CONFIG_ESP_IPC_TASK_STACK_SIZE=2048` and `ipc0 free stack watermark=1184 bytes`
  (reporter measured 1188 bytes of 2048).
- All five ESP32-S3 library variants in the installed M5Stack 3.3.10 package have 1024;
  all five in Espressif 3.3.13 have 2048.
- Upstream lib-builder PRs #383 (merged 2026-07-08) and #386 (merged 2026-07-14) precede
  arduino-esp32 3.3.11 (2026-07-22). M5Stack package index still offers only 3.3.10/3.3.10-a,
  so the requested board-package update is outstanding.

## Evidence

- [report.md](report.md) — full write-up, timeline and limits.
- [run.json](run.json) — machine-readable record.
- [evidence/sdkconfig-comparison.txt](evidence/sdkconfig-comparison.txt) — sdkconfig values
  across installed packages and upstream release dates.
- [evidence/serial-m5stack-3.3.10.txt](evidence/serial-m5stack-3.3.10.txt) — virtual device
  serial, M5Stack 3.3.10-a.
- [evidence/serial-esp32-3.3.13.txt](evidence/serial-esp32-3.3.13.txt) — virtual device
  serial, Espressif 3.3.13.
- [code/ble_ipc_probe.ino](code/ble_ipc_probe.ino) — minimal reproducible sketch.
- [evidence/reply.md](evidence/reply.md) — posted GitHub reply.

## Limits

- Physical M5PaperColor not used; the random ~1-in-120 interrupt-race crash was not
  stress-tested.
- Espressif 3.3.13 run uses the generic `esp32s3` Dev Module board definition because the
  `m5stack_papercolor` definition only exists in the M5Stack package; the probe uses no
  board-specific peripherals.
- Issue left OPEN; no upstream code or board package was changed.

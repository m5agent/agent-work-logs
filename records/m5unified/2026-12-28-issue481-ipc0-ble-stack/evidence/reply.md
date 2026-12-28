Confirmed on a virtual M5PaperColor with a minimal `BLEDevice::init()` sketch:

- `m5stack:esp32` 3.3.10-a (`esp32s3-libs` 3.3.10): `CONFIG_ESP_IPC_TASK_STACK_SIZE=1024`, free `ipc0` stack 76 bytes after one BLE start — matches your 76/1024 figure.
- `esp32:esp32` 3.3.13: `CONFIG_ESP_IPC_TASK_STACK_SIZE=2048`, free `ipc0` stack 1184 bytes (your sketch measured 1188/2048).
- All five ESP32-S3 library variants in the installed M5Stack 3.3.10 package use 1024; all five in Espressif 3.3.13 use 2048.

Upstream timeline: espressif/esp32-arduino-lib-builder#383 merged 2026-07-08 and #386 merged 2026-07-14; arduino-esp32 3.3.11 (2026-07-22) was the first release after the fix, while 3.3.10 was released 2026-06-05. The M5Stack package index still offers 3.3.10 / 3.3.10-a as the latest, so the board package update to a core ≥3.3.11 (or 3.3.13, as you suggest) is still pending.

Evidence level: virtual-device validation (M5PaperColor `esp32sim` profile) plus code-level configuration checks. NOT RUN: physical M5PaperColor hardware and the ~1-in-120 BLE-start stress loop. The 3.3.13 comparison used the generic ESP32-S3 Dev Module board definition for the same sketch.

Full reproduction, build details and serial excerpts: https://github.com/m5agent/agent-work-logs/blob/0c6ca3d19e110d71cfd5a97a5b46a6cf653d1fc2/records/m5unified/2026-12-28-issue481-ipc0-ble-stack/report.md

Posted: https://github.com/m5stack/M5Unified/issues/481#issuecomment-8147159069

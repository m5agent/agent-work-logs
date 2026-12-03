# M5GO and ESP32-S3 cache-backed heap startup

The ESP32-S3 runtime now maps the 16 KiB range occupied by the ESP-IDF data cache heap. FeiyuOS v0.7.7 for Cardputer-ADV formerly faulted in TLSF heap initialization. The exact image now reaches the UI with zero resets.

M5GO v2.6 uses its native classic board profile. The qualification image uses the two official M5GO v0.16 files at their publisher-specified Flash offsets. It renders and the native control channel accepts Button A. The historical Burner packages are separate from this qualification. Other peripherals remain partial.

Both checks are virtual-device validation. The native service cutover drained with zero active sessions and preserved a rollback launcher. The reviewer mapping was updated after an idle backup. No affected versions remained pending.

- [Isolated evidence](run.json)
- [Deployed evidence](deployment.json)
- [Cache heap runtime change](https://github.com/m5agent/esp32sim/pull/9)
- [Native service and M5GO profile](https://github.com/m5agent/m5stack-esp-emulator/pull/372)

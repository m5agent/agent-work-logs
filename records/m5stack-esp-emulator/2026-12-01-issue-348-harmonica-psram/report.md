# StackChan Harmonica Coach black frame

[#348](https://github.com/m5agent/m5stack-esp-emulator/issues/348) used the submitted firmware SHA-256 `250bb73df17a2cb52ae3b287eb220c5593e70ccd9dbc5bbc265f0fc8ccacb9e4`. The exact 16 MiB merged image was `34879b9d1a043ddd060719c599811b74417259891ba6aeccee5a3e78eaaaa8e6`. The isolated Device Service reproduction remained black for 68.67 seconds with no watchdog or core-dump re-entry. A CLI probe used the same release-pinned esp32sim `30539bf1a48bb1406716517ec763de9928da6fc1`, ROM and StackChan model for the bus diagnostics. [Original Device Service reproduction](https://github.com/m5agent/agent-work-logs/blob/5bdf9b19504b2385174d5e7c922d0060a28fe247/records/m5stack-esp-emulator/2026-12-01-issue-343-reviewer-watchdog/report.md)

StackChan uses 8 MiB **quad** PSRAM. The saved firmware issues octal PSRAM mode-register operations, including `0x4040`. Its exact executable reads the PSRAM-initialized byte at `0x3fcb54e4` from function `0x42032a84`; the M5GFX initialization call is at `0x4204089e`. The byte becomes 1 with the standard emulated memory and stays 0 in the no-PSRAM diagnostic. The pinned M5GFX reference returns that initialization state under `CONFIG_SPIRAM_MODE_OCT`, and the CoreS3-family detector rejects the whole family before its first I²C address when those pins are reserved. [Official StackChan specification](https://docs.m5stack.com/en/StackChan/) · [M5GFX package guard](https://github.com/m5stack/M5GFX/blob/504242a08f9f0518455596316cd83e92c66aeb10/src/board_detect/detection_package.inl#L1-L10) · [CoreS3-family detector](https://github.com/m5stack/M5GFX/blob/504242a08f9f0518455596316cd83e92c66aeb10/src/board_detect/m5/esp32s3_cores3.inl#L358-L370)

| Virtual-device case | Panel bytes | Pixels written | Nonblack pixels captured |
| --- | ---: | ---: | ---: |
| Exact Harmonica image, standard 8 MiB emulation | 0 | 0 | 0 |
| Same bytes, emulated PSRAM disabled for diagnosis | 7065722 | 3532800 | 76800 |
| Known StackChan display example, standard 8 MiB emulation | 257280596 | 123395903 | 76800 |

The standard case prints `[lcd] sprite, PSRAM yes` and `[boot] ready`; the panel remains asleep and its backlight stays off. With PSRAM disabled, the guest reports an OPI PSRAM ID error, continues into the detector, and drives the panel and backlight. The two tested pull-up settings produced identical GPIO traces in the failing configuration, where no LCD bus transaction occurred.

The submitted image was built for octal PSRAM, which makes its display autodetection incompatible with this board. The no-PSRAM run is a diagnostic control. A corrected quad-PSRAM firmware build, full audio validation, and physical hardware validation are NOT RUN.

[Exact image, frame and trace hashes](evidence/display-summary.json)

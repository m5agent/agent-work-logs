# Cardputer and Cardputer-ADV shared SPI3 with SD attached

- Date `2026-12-23`
- Result `PARTIAL` overall and `PASS` for the exact-firmware display fix
- Work type `code_change`
- Environment macOS arm64, native esp32sim CLI, both Cardputer board profiles, blank 64 MiB FAT32 image
- Source [Issue #487](https://github.com/m5agent/m5stack-esp-emulator/issues/487) · [Fixed source](https://github.com/m5agent/esp32sim/commit/50e0ab2810b0457a994dfbe5f2c642ca77788ff1)

With firmware meshcore-cardputer v1.1.0 and an SD image attached, both virtual boards render the same 240 × 135 Setup frame as the no-SD control. The frame has 8,140 non-black pixels. The baseline with SD attached is black on both boards. The regression also checks SD command responses and idle MISO.

- [Report and reproduction commands](report.md)
- [Run metadata and check results](run.json)
- [Per-run framebuffer and SD counters](evidence/firmware-summary.json)

This record covers native virtual-device validation. Physical hardware, QEMU, Device Service and browser execution of this firmware were not run.

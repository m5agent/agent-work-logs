# Device Service esp32sim default qualification follow-up

- Date `2026-11-30`
- Result `PARTIAL` (virtual-device validation)
- Work type `code_change`
- Source [Device Service migration qualification](https://github.com/m5agent/agent-work-logs/blob/95c7a65b3665d7165b5c018fc6ee003e3f8fb65c/records/m5stack-esp-emulator/2026-11-28-device-service-defaults-qualification/report.md)
- Service comparison base `m5agent/m5stack-esp-emulator @ 872c92e18408696c1a12f4c5a9ed5db119f18adf`
- Environment macOS arm64, isolated native Device Service and submission-disabled saved-snapshot reviewer

Eleven additional devices have evidence for the esp32sim default. The checks recovered the original PaperMono FAT seed, matched StickC Plus2 RTC writes, and verified the saved Core2 2048 game on both runtimes. StackChan NEC reaches its guest receiver. Its full fixture still has open magnetometer and power assertions.

- [Report and reproduction](report.md)
- [Run summary](run.json)
- [Bounded evidence receipts](evidence/)

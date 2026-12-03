# Simulator product series audit

- Date: 2026-12-03
- Result: PARTIAL
- Work type: code_change
- Source: [PR 380](https://github.com/m5agent/m5stack-esp-emulator/pull/380)
- Head: `3d4b9380055600bbf8a4b60371edf70dfb51ef48`
- Environment: Chromium and the native esp32sim Device Service

Audited 44 board entries against official sources and corrected five series assignments. Feature picks lead their series. Name ordering determines the remaining positions. The candidate site passed the picker checks and Chain Captain virtual-device test. Both deployed services returned the merged browser manifest and passed browser readback.

- [Report](report.md)
- [44-device source audit](evidence/product-audit.md)
- [Run information](run.json)

Full guest matrix and physical hardware were not run.

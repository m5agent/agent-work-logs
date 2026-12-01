# ESP32-C61 and CoreMatrix C158

- Date `2026-12-01`
- Result `PARTIAL`
- Work type `code_change`
- Source [CoreMatrix](https://docs.m5stack.com/en/core/CoreMatrix)
- Simulator candidate `3d857cc26a2a85086a7a595c00036a016c7db28e`
- Environment macOS arm64, the native simulator and an isolated Chromium workbench

The official UIFlow2 v2.5.4 image boots through the pinned C61 mask ROM. Device Service captured the stock display, USB REPL and PM1 button states. Chromium produced the same cross, nine interaction frames and the tutorial “Hi” as QEMU-WASM and removed the simulator Worker when stopped.

- [Full report and outstanding gates](report.md)
- [Structured results](run.json)
- [Runtime and per-case receipts](evidence/qualification-summary.json)
- [8 MiB PSRAM probe source](code/psram-probe/main/main.c)

Physical power, RF, optics and acoustics were outside this virtual-device validation.

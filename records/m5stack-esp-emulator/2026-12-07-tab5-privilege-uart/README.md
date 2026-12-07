# Tab5 user-mode startup and UART2 configuration

- Date `2026-12-07`
- Result `PASS` for both startup criteria under virtual-device validation
- Work type `issue / code change`
- Issues [#423](https://github.com/m5agent/m5stack-esp-emulator/issues/423) and [#419](https://github.com/m5agent/m5stack-esp-emulator/issues/419)
- Native esp32sim `95c8d62f933795a1c8ba2a5ebbee21b69f3c750c` and Device Service `b490175fe5eadd4811025c486206772c749e2634`
- Virtual Tab5 ESP32-P4 with 16 MiB Flash, 32 MiB PSRAM and default blank microSD

The fixed runtime displayed all three sandbox apps past their first U-mode system call. MeshCore-P4 finished the GPS UART startup path and kept updating its radio connection screen.

- [Execution and reproduction](report.md)
- [Structured run](run.json)
- [Firmware, serial, framebuffer and cleanup summary](evidence/replays-summary.json)
- [Build and verification summary](evidence/checks-summary.json)

Physical Tab5, keyboard entry, dictionary lookup, GPS acquisition and RF transport were `NOT RUN`.

- [Merged-base PMP performance and firmware replays](runtime-refresh.md)

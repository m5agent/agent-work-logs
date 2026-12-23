# Tab5 hardware JPEG decoder

- Date `2026-12-23`
- Result `PARTIAL`
- Work type `code_change`
- Environment `virtual-device validation`, native ARM64 esp32sim, Tab5 with 16 MiB Flash and 32 MiB PSRAM
- Source `m5agent/esp32sim` at `d8dea192e7a94e0ea34c6655d9b271b09eca1608`, based on `3266dad3a5a506ff530ff2752d913a9bff5560ca`
- Issue [m5stack-esp-emulator #490](https://github.com/m5agent/m5stack-esp-emulator/issues/490)

Breezy Island Holiday v4.1.0 completed two JPEG decodes and showed a nonblack cottage frame. The separate I2C0 receive store fault still interrupted the run after 7.295 seconds of virtual time. Physical Tab5 validation and matched-ELF symbolization were NOT RUN.

- [Report and reproduction](report.md)
- [Structured run](run.json)
- [Execution summary](evidence/replay-summary.json)

- [Additional verification](verification.md)
- [PR #78 review fixes and 60-second replay](review-fixes.md)
- [DMA2D descriptor re-review and final validation](dma2d-rereview.md)
- [DMA2D TX successor fault reproduction and fix](dma2d-tx-successor-fault.md)
- [DMA2D whole-pixel writeback on TX descriptor fault](dma2d-whole-pixel-writeback.md)
- [DMA2D RX descriptor completion on a TX fault](dma2d-rx-descriptor-completion.md)
- [DMA2D zero-size RX descriptor rejection](dma2d-zero-size-rx.md)

# Chain Captain firmware and Chain UART

- Date `2026-12-03`
- Result `PASS` for the UserDemo encoder path. Overall `PARTIAL`.
- Work type `code_change`
- Source [Official UserDemo V0.2](https://github.com/m5stack/M5Chain-Captain-UserDemo/releases/tag/V0.2)
- Execution macOS ARM64 native Device Service with esp32sim

The virtual Chain Captain booted to a 240 × 240 frame. The guest enumerated five Chain accessories. Its Encoder detail value changed from 0 to 192 after a host fixture was read through the ESP32-S3 UART.

[Report](report.md) · [Run receipt](run.json) · [Evidence summary](evidence/summary.json)

[Combined runtime retest](evidence/combined-runtime-summary.json)

[Deployed UserDemo replay](evidence/deployed-userdemo-summary.json)

[Arduino Encoder example replay](evidence/encoder-example-summary.json) · [Captain board adaptation](patches/0001-captain-board-setup.patch)

Apply the board adaptation to the pinned M5Chain checkout, then build the example with the `esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi` FQBN and the same checkout as the Arduino library. The merged image reaches the M5Chain device list, then reads the injected count through UART.

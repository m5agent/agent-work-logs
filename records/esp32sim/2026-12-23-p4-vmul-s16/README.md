# ESP32-P4 PIE v2.2 signed lane multiplication and addition

- Date `2026-12-23`
- Result `PASS` for the Glassland3D first-frame target in virtual-device validation
- Work type `code_change`
- Source `m5agent/esp32sim@ef68a43ae4baae008d5a18df343887c3148e835a`
- Issue [#474](https://github.com/m5agent/m5stack-esp-emulator/issues/474)
- Environment ESP32-P4 CoreP4X and Tab5 native CLI on Apple Silicon, with JIT and interpreter replays. Espressif esp-emu v1.6.0 supplied a separate instruction oracle.

## Result

The CoreP4X emulator now reaches a rendered Glassland3D v1.19.0 scene within five emulated seconds. Both execution modes produced the same 480×480 PNG with all 230,400 pixels non-black and 275 DSI scans. The captured scene is upside down in the raw PNG. Validation covers first render and boot to the TulipCC prompt.

## Review follow-up

The [PR #84 follow-up](review-fix.md) records the CFG and rounding fixes, the esp-emu instruction comparison and the ten firmware replays on the updated runtime.

## Files

- [Validation report](report.md)
- [Run configuration and checks](run.json)
- [Guest replay summaries](evidence/replays-summary.json)
- [Replay and instruction probe source](code/)

Physical hardware, browser-WASM firmware execution, and post-boot interaction were outside this run.

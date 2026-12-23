# ESP32-P4 PIE decoder verification

- Date · 2026-12-23
- Result · **PARTIAL**. Both execution modes passed the original fault sites on all five exact images. Four reached the MicroPython REPL. Glassland3D reached DSI setup and hit a later unimplemented instruction.
- Work type · Code change and virtual-device validation
- Source · [esp32sim candidate commit](https://github.com/m5agent/esp32sim/commit/aac0136e5d9849c091f0fb43efe31d2747c391c7)
- Environment · Native ARM64 macOS simulator, Rust stable 1.100.1, CoreP4X rev 3 and Tab5 rev 0 ROMs

## Evidence

- [Report and reproduction commands](report.md)
- [Run metadata and coverage](run.json)
- [Ten baseline and ten candidate firmware runs](evidence/firmware-replay-summary.json)
- [Rust, Clippy, assembler, and source check summary](evidence/test-summary.json)
- [PR #83 CFG readback correction](pr83-cfg-follow-up.md)

## Remaining coverage

Glassland3D full rendering is incomplete at `esp.vzip.8`. Physical hardware, exact-firmware browser sessions, post-boot application interactions, and private external objdump listings were **NOT RUN**.

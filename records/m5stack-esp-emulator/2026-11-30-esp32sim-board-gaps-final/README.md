# ESP Emulator board gaps follow-up

- Date `2026-11-30`
- Result `PARTIAL`
- Work type `code_change`
- Source [Issue #238](https://github.com/m5agent/m5stack-esp-emulator/issues/238) and [final-default milestone](../2026-11-30-esp32sim-final-device-defaults/report.md)
- Native simulator source `5eea9aa54ae3bd5d4c49e61a105ed55b04b9f45b` and candidate service `b7ecd61d5b2d0a77ddf51cf8ad6605f7f9b61ad8`
- Environment macOS arm64, native esp32sim, isolated Device Service sessions, pinned ROMs and guest images

Virtual-device validation passed for the StackChan BMM150 AUX path, Basic v2.7 stock charging and corrected SD/WAV cases, and both saved frame replays. The exact StopWatch Demo Plus reached the STA data plane in a portable diagnostic. The managed saved job and cross-runtime Tab5 recording parity remain open.

- [Full report](report.md)
- [Machine-readable run](run.json)
- [Bounded evidence summary](evidence/summary.json)

Source changes are recorded by commit. Firmware binaries, raw session captures, and private worker configuration are excluded. Physical hardware and resident rollout execution were outside this run.

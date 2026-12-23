# Tab5 ST7123 DCS initialization and display ID

- Date — 2026-12-23
- Result — PARTIAL. Virtual-device panel regression PASS.
- Work type — code change
- Source — [#485](https://github.com/m5agent/m5stack-esp-emulator/issues/485), [#489](https://github.com/m5agent/m5stack-esp-emulator/issues/489)
- Revision — [esp32sim commit](https://github.com/m5agent/esp32sim/commit/5f536f223927b1428c8cc4c0a9967b5119811091)
- Environment — native esp32sim on Apple arm64, Tab5 auto profile with ST7123, 16 MiB Flash and 32 MiB PSRAM

CORE5, TabChess and Fallout each reached a non-black scanout after the panel woke. Fallout read `71 23 00` through the DSI host RX FIFO and printed the ID before rendering. Both new model tests reproduced the original failures before passing with the fix.

- [Report and reproduction commands](report.md)
- [Structured run](run.json)
- [Replay evidence summary](evidence/replay-summary.json)
- [Replay script](code/replay.py)

The runs cover panel initialization and first frames. Physical Tab5 measurements, online TabChess play and Fallout gameplay are NOT RUN.

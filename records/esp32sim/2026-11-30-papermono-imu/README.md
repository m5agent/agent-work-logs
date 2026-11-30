# PaperMono IMU documentation replay

- Date `2026-11-30`
- PaperMono IMU result `PASS` in two native virtual-device trials
- Type `code_change`
- Source [esp32sim c7255038](https://github.com/m5agent/esp32sim/commit/c725503807a458cb817bfe980c787e9f6b15fa3d)
- Environment macOS arm64, esp32sim native CLI, PaperMono model with ROM boot

The prior checker compared a changing IMU screen to one fixed frame. The replacement validates two held inputs and the stationary control by checking the BMI270 bus reads and decoding the six displayed values. The rebuilt binary matches the exact hash originally withheld.

- [Report and reproduction](report.md)
- [Structured run](run.json)
- [Historical frame comparison and trial evidence](evidence/imu-summary.json)
- [Regression and publication results](evidence/regression-summary.json)
- [Published firmware manifest](https://github.com/m5agent/m5stack-firmware-archive/blob/9803a2ebb182082470cf9bc8485822e93bfd5a8e/devices/papermono/arduino-docs/imu/firmware.json)

The original firmware is unavailable for re-execution. Physical validation and a PaperMono browser-WASM replay were not run.

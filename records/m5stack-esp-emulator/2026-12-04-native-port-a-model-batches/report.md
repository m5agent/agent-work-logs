# Native Port A Unit models and board routing

Official UIFlow2 v2.5.5 virtual-device validation passed on CoreS3 for ByteButton (0x47), ByteSwitch (0x46), Thermal2 (0x32), BMM350 (0x14), and PaHub v2.0/v2.1 (0x70). ByteButton and ByteSwitch shared one bus. Thermal2 and BMM350 shared one bus. Each PaHub variant isolated two Joystick2 peers responding at the same downstream I2C address.

Basic v2.7 (4 MiB image), Dial, Tab5 and Nesso N1 each ran the same three-device Joystick2, NCIR2 and 4Relay probe and emitted MATRIX_PASS. An earlier Basic v2.7 run with the 16 MiB image failed at import due to the 4 MiB board profile. Every successful probe stopped with purge=0. Results apply to virtual-device behavior and these firmware/runtime identities.

DoF6/9/10 shared one CoreS3 session through separate PaHub channels. All three returned the configured acceleration, gyro and temperature values. DoF10 returned 1002.5 hPa over the stock SPL06 driver protocol with synthetic coefficients. Servos8 V2 returned 73 degrees and 11800 mV with RGB writeback. Both INA226 variants shared address 0x41 behind separate PaHub channels and returned the expected voltage, current and power. BLDC Driver and AC Measure shared a session and exercised numeric readback and register writes.

8Angle and CardKB2 also passed together in one stock CoreS3 firmware session. The fixture returned ADC12 2048/4095, ADC8 128, switch asserted, RGB writeback, key A and CardKB2 firmware version 1. A separate isolated Device Service preflight returned 409 unit_address_conflict for direct equal-address INA226 attachments.

Native admission covers all ten currently cataloged esp32sim Port A boards. The final Node 22 platform run passed 2631 tests with 11 skips. The broader catalog model port remains PARTIAL: 19 native models validated including the three pre-existing models, and 71 implemented host models remain to port.

## Source changes

- [Shared bus runtime #21](https://github.com/m5agent/esp32sim/pull/21) and [host #399](https://github.com/m5agent/m5stack-esp-emulator/pull/399)
- [Byte Units runtime #22](https://github.com/m5agent/esp32sim/pull/22) and [host #400](https://github.com/m5agent/m5stack-esp-emulator/pull/400)
- [Thermal2/BMM350 runtime #23](https://github.com/m5agent/esp32sim/pull/23) and [host #401](https://github.com/m5agent/m5stack-esp-emulator/pull/401)
- [PaHub and C6/P4 runtime #24](https://github.com/m5agent/esp32sim/pull/24) and [host #402](https://github.com/m5agent/m5stack-esp-emulator/pull/402)
- [DoF runtime #25](https://github.com/m5agent/esp32sim/pull/25) and [host #403](https://github.com/m5agent/m5stack-esp-emulator/pull/403)
- [Servos and INA226 runtime #26](https://github.com/m5agent/esp32sim/pull/26) and [host #404](https://github.com/m5agent/m5stack-esp-emulator/pull/404)
- [BLDC Driver and AC Measure runtime #27](https://github.com/m5agent/esp32sim/pull/27) and [host #405](https://github.com/m5agent/m5stack-esp-emulator/pull/405)
- [8Angle and CardKB2 runtime #28](https://github.com/m5agent/esp32sim/pull/28) and [host #406](https://github.com/m5agent/m5stack-esp-emulator/pull/406)

## Evidence

- [2026-12-04-native-input-unit/summary.json](https://github.com/m5agent/m5stack-esp-emulator/blob/4a9f6b46d4b37a1012aa10fb911fa7a26d6f8c7d/docs/evidence/2026-12-04-native-input-unit/summary.json)
- [2026-12-04-native-dof/summary.json](https://github.com/m5agent/m5stack-esp-emulator/blob/09b57c0704e78bc27254e13705c3cb1915acedc5/docs/evidence/2026-12-04-native-dof/summary.json)
- [2026-12-04-native-servo-ina/summary.json](https://github.com/m5agent/m5stack-esp-emulator/blob/3dfc7e2784d7993e6b41d585d5208e5be46d5676/docs/evidence/2026-12-04-native-servo-ina/summary.json)
- [2026-12-04-native-drive-ac/summary.json](https://github.com/m5agent/m5stack-esp-emulator/blob/6827f54608205c1f5630abae432d443b9dab324f/docs/evidence/2026-12-04-native-drive-ac/summary.json)
- [2026-12-04-native-byte-unit/summary.json](https://github.com/m5agent/m5stack-esp-emulator/blob/187c38e62c134af00c718fb490fa0e7f691c843f/docs/evidence/2026-12-04-native-byte-unit/summary.json)
- [2026-12-04-native-thermal2/summary.json](https://github.com/m5agent/m5stack-esp-emulator/blob/41050b93b206668201de4206a568f0fa27e060d1/docs/evidence/2026-12-04-native-thermal2/summary.json)
- [2026-12-04-native-bmm350/summary.json](https://github.com/m5agent/m5stack-esp-emulator/blob/41050b93b206668201de4206a568f0fa27e060d1/docs/evidence/2026-12-04-native-bmm350/summary.json)
- [2026-12-04-native-pahub/summary.json](https://github.com/m5agent/m5stack-esp-emulator/blob/d566b263544bb2433310594193b8db1af46ce49c/docs/evidence/2026-12-04-native-pahub/summary.json)
- [2026-12-04-native-pahub/cross-chip.json](https://github.com/m5agent/m5stack-esp-emulator/blob/d566b263544bb2433310594193b8db1af46ce49c/docs/evidence/2026-12-04-native-pahub/cross-chip.json)

## Final regression checks

The requested foundation host head passed 2,630 tests with 11 skips under
Node 22. The final source-changing host head passed 2,631 tests with 11 skips.
The documentation follow-up passed 32 affected checks. Repo validators and PR
scope passed.

On runtime head `8e37c86c73ce8dfd9c0f0f1b807e0ab9f98b9df5`, workspace and WASM
Clippy passed. The release workspace tests first stopped on a missing S31 ROM.
The complete pinned ROM cache resolved it. The workspace recheck passed 2,153
tests and identified 26 failures across three CLI targets that required the
pinned P4 firmware images. After fetching them, the same workspace test
executables passed all 78 co-simulation, goldens and host-control cases,
covering the 26 failures. The pause for shared resource load was handled on the
owned test process. Downloaded fixture files and build targets were removed.

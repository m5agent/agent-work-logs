# Five native CoreS3 Port A I2C Units

The final five I2C Units in the campaign now have native CoreS3 Port A models.
The host admits creation fixtures and configures the native I2C controller.
The host pins the runtime at `13a881963b515739da75b84ba839a9a6342acfbc`. [Host source](https://github.com/m5agent/m5stack-esp-emulator/blob/b2cb376370f8952496cb03bdf04dea659e8c9fce/scripts/esp32sim-runtime.lock.json) · [Runtime source](https://github.com/m5agent/esp32sim/commit/13a881963b515739da75b84ba839a9a6342acfbc)

| Unit | Address | Guest observation |
| --- | --- | --- |
| Encoder Motor Driver | 0x2F → 0x2E | Signed encoder −321, firmware 1 |
| Encoder4 Motor Driver | 0x24 → 0x25 | Channel 4 count −103, firmware 1, correct PID defaults and independent soft-start bit |
| DigiClock | 0x30 | Segment bytes for 12:34, firmware 1 |
| KMeter | 0x66 → 0x67 | I2C readback −12.25 °C and 23.5 °C. Stock driver fails at private constant lookup. |
| Mini BPS v1.1 | 0x70 | 25.0 °C, 1013.25 hPa, 0.0 m at the reference pressure |

The Mini BPS product page and PDF list 0x70. The product address index and Arduino QMP6988 class default list 0x56. The QMP6988 datasheet maps grounded SDO
to 0x70, and the board schematic grounds SDO. Product-specific Arduino examples
and the stock UIFlow2 QMP6988 path both use 0x70. [Register sources](https://github.com/m5agent/m5stack-esp-emulator/blob/b2cb376370f8952496cb03bdf04dea659e8c9fce/docs/evidence/2026-12-05-native-port-a-final/register-sources.md)

Run the [CoreS3 Device Service probe](https://github.com/m5agent/m5stack-esp-emulator/blob/b2cb376370f8952496cb03bdf04dea659e8c9fce/tests/uiflow2/native_port_a_final/README.md)
with the pinned native runtime and stock firmware. Five isolated sessions ran
through the guest I2C controller, produced evidence ZIP hashes and stopped with
purge disabled. The readback and binary, firmware and ROM hashes are recorded
together. [Guest evidence](https://github.com/m5agent/m5stack-esp-emulator/blob/b2cb376370f8952496cb03bdf04dea659e8c9fce/docs/evidence/2026-12-05-native-port-a-final/summary.json)

Host checks used Python 3.13, Node 22 and Pillow. The platform suite completed
2,637 tests including 11 skips. The four registry validators, PR scope and
duplicate-key scan across 696 JSON files passed. The final native Port A Rust
test filter passed 50 tests.

No physical hardware was tested. Model limits include motor motion, real
closed-loop response, display optics, KMeter low-power timing and pressure
sensor physics. Roll back by reverting the host model admission and runtime
pin together. No live service deployment was performed.

## Review follow-up

The DigiClock replay on runtime `400504314083c738e193c92e9a239847e04dc682` matched all 36 M5 glyphs
through both stock UIFlow2 write paths and guest I2C segment readback. It
corrects 7, J and Z. The runtime controller test checks a KMeter address-change
NACK when the new address is occupied. The host records the HY2.0-4P connector
for all four newly registered Grove Units and documents the KMeter driver
failure as a private class-body `const()` lookup.

The host now pins the follow-up runtime. Earlier Unit sessions retain their
original runtime identity. [DigiClock replay](https://github.com/m5agent/m5stack-esp-emulator/blob/76a6c45708b098c7583173239c6b239ed6a12d37/docs/evidence/2026-12-05-native-port-a-final/digi-clock-glyphs.json) · [Runtime PR](https://github.com/m5agent/esp32sim/pull/39) · [Host PR](https://github.com/m5agent/m5stack-esp-emulator/pull/418)

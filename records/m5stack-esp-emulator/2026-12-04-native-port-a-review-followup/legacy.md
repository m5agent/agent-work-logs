# Legacy Unit batch virtual-device validation

Stock UIFlow2 v2.5.5 firmware on CoreS3 exercised the [legacy Unit runtime](https://github.com/m5agent/esp32sim/pull/29). The guest accessed every Unit through the emulated I2C controller. Two Joystick revisions at 0x52 used separate PaHub channels.

| Model | Guest result |
| --- | --- |
| Joystick v1 | X 35, Y 207, button true |
| Joystick v1.1 | X 201, Y 49, button false |
| NCIR v1 | Ambient 23.25 °C, object 37.65 °C |
| Unit ID | Revision 0x260, synthetic serial assertion passed, deterministic random result 20 |

The guest emitted MATRIX_PASS. The session was stopped with purge disabled and the isolated state was deleted. The Unit ID case covers command framing and synthetic identification and random readback. Secure-element key and cryptographic operations were not exercised.

[Exact runtime, firmware and serial marker evidence](https://github.com/m5agent/m5stack-esp-emulator/blob/d893186bee5afc921ca12be0b23a548550f00a4a/docs/evidence/2026-12-04-native-legacy/summary.json).

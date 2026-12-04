# Native Port A Unit models and board routing

2026-12-04 · Code change · PARTIAL

Official UIFlow2 v2.5.5 virtual-device validation passed on CoreS3 for ByteButton (0x47), ByteSwitch (0x46), Thermal2 (0x32), BMM350 (0x14), and PaHub v2.0/v2.1 (0x70). ByteButton and ByteSwitch shared one bus. Thermal2 and BMM350 shared one bus. Each PaHub variant isolated two Joystick2 peers responding at the same downstream I2C address.

Basic v2.7 (4 MiB image), Dial, Tab5 and Nesso N1 each ran the same three-device Joystick2, NCIR2 and 4Relay probe and emitted MATRIX_PASS. An earlier Basic v2.7 run with the 16 MiB image failed at import due to the 4 MiB board profile. Every successful probe stopped with purge=0. Results apply to virtual-device behavior and these firmware/runtime identities.

DoF6/9/10 shared one CoreS3 session through separate PaHub channels. All three returned the configured acceleration, gyro and temperature values. DoF10 returned 1002.5 hPa over the stock SPL06 driver protocol with synthetic coefficients. Servos8 V2 returned 73 degrees and 11800 mV with RGB writeback. Both INA226 variants shared address 0x41 behind separate PaHub channels and returned the expected voltage, current and power. BLDC Driver and AC Measure shared a session and exercised numeric readback and register writes.

8Angle and CardKB2 also passed together in one stock CoreS3 firmware session. The fixture returned ADC12 2048/4095, ADC8 128, switch asserted, RGB writeback, key A and CardKB2 firmware version 1. A separate isolated Device Service preflight returned 409 unit_address_conflict for direct equal-address INA226 attachments.

Native admission covers all ten currently cataloged esp32sim Port A boards. The final Node 22 platform run passed 2631 tests with 11 skips. The broader catalog model port remains PARTIAL: 19 native models validated including the three pre-existing models, and 71 implemented host models remain to port.

[Report](report.md) · [Structured record](run.json)

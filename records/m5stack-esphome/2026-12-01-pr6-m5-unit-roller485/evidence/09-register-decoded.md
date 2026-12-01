# Guest-side register read-back (probe2)

Session `8b150fd6ae3f49b09223dc8cf46c3a11` (local Device Service, CoreS3 QEMU +
Roller485 model on PORT.A, 0x64). The probe firmware wrote commands through the
component and then read the unit registers over the same guest I2C bus, so the
bytes below are what the model held after the component's writes. Values are
hex, little-endian for 32-bit fields.

| Phase | Register bytes | Decode |
| --- | --- | --- |
| P1 speed | `00..03`: `01 01 00 00` | output=1, mode=1 (Speed) |
| P1 speed | `40..43`: `F0 49 02 00` | 0x000249F0 = 150000 = 1500.00 rpm target |
| P1 speed | `50..53`: `80 38 01 00` | 0x00013880 = 80000 = 800.00 mA speed limit |
| P1 speed | `10..12`: `00 00 64` | RGB brightness = 0x64 = 100 |
| P1 speed | `30..33`: `00 00 00 01` | B=0, G=0, R=0, mode=user (light off at boot) |
| P2 position | `00..03`: `01 02 00 00` | output=1, mode=2 (Position) |
| P2 position | `80..83`: `41 23 00 00` | 0x00002341 = 9025 = 90.25 deg target |
| P2 position | `20..23`: `60 EA 00 00` | 0x0000EA60 = 60000 = 600.00 mA position limit |
| P3 LED | `0C..0F`: `00 00 00 01` | system=0, error=0, key-mode=0, stall protection=1 |
| P3 LED | `30..33`: `00 7F FF 01` | B=0, G=127, R=255, user mode (mid-transition) |
| P4 off | `00..03`: `00 02 00 00` | output=0, mode=2 |
| P4 off | `0C..0F`: `00 00 00 00` | stall protection=0 |
| P4 off | `30..33`: `00 80 FF 01` | B=0, G=128, R=255, user mode (settled) |
| P5 reset | `00..03`: `00 02 00 00` | output=0, mode=2 (unchanged by reset) |

Register groups not changed in this run stayed at the model defaults:
`0x20/0x50` started at 1200 mA, `0x34` VIN=12.00 V, `0x38` temp=30 deg C,
`0x3C` encoder=0, `0x60/0x90/0xC0` readbacks=0.

Status text on the same run: boot `Status Standby (system status 0, error code 0)`,
then `Status Running (system status 1, error code 0)` in the first session after
the motor was on and the stall reset was written.

The `0x30..0x33` green byte is 127 at P3 and 128 at P4 because the light's
default 1 s transition was still running when P3 sampled; 128 is the settled
`50% * 255` value. This is a LightState transition detail, not a component
rounding defect.

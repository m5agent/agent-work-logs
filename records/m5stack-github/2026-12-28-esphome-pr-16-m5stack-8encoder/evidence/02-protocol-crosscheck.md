# Unit 8Encoder protocol cross-check

Sources:
- Official UIFlow2 driver `m5stack/uiflow-micropython` `m5stack/libs/unit/encoder8.py`
  (local checkout, `_ENCODER8_ADDR=0x41`, register table lines 29-43).
- Device Service Unit catalog `/api/v1/units/8encoder` (checked 2026-12-28).
- ESP32SIM QEMU Unit controller model (`patches/qemu-m5stack-peripherals/0035-unit-i2c-controls.patch`,
  `CONTROL_ENCODER8` snapshot/write handling).

| Item | Official driver / model | PR implementation | Result |
| --- | --- | --- | --- |
| I2C address | 0x41 (default) | `i2c_device_schema(0x41)` (`__init__.py:30`) | match |
| Encoder counters | 0x00..0x1F, 8 x int32 LE | `REG_ENCODER=0x00`, 4-byte LE read per channel (`m5stack_8encoder.cpp:11,81-93`) | match |
| Increment | 0x20..0x3F, int32 LE, clear-on-read | not used; component diffs absolute counter values | acceptable, documented in PR |
| Counter reset | 0x40..0x47 write 1 | not used | acceptable |
| Buttons | 0x50..0x57, 0 = pressed (active low) | `REG_BUTTON=0x50`, `data == 0` (`m5stack_8encoder.cpp:12,95-122`) | match |
| Slide switch | 0x60, 0/1 bool | `REG_SWITCH=0x60`, `data != 0`, rejects >1 (`m5stack_8encoder.cpp:13,59-78`) | match; model reports 0/1 |
| Firmware | 0xFE, uint8 | `REG_FIRMWARE=0xFE`, read once and retried until known (`m5stack_8encoder.cpp:14,54-57`) | match; model reports 1 |
| I2C transaction | register select then STOP, then read | separate `write(&reg,1)` then `read(data,len)` (`m5stack_8encoder.cpp:38-40`) | match vendor STOP-before-read requirement |
| RGB LEDs | 0x70..0x8A, 9 LEDs | not controlled; explicitly documented in PR body | documented scope |

Signed delta/rollover logic (`m5stack_8encoder.cpp:17-35`, `m5stack_8encoder.h:19-36`):
unsigned 32-bit subtraction, reinterpret as signed 64-bit delta, clamp to configured int32
[min_value, max_value], publish only on value change, reset baseline after a read failure.
Schema `validate_range` (`sensor.py:30-43`) rejects min>=max and clamps omitted initial_value.
Duplicate sensor channel / button / switch validation uses local `unique_platform_key`
(`__init__.py:34-52`, `sensor.py:83-88`, `binary_sensor.py:37-42`).

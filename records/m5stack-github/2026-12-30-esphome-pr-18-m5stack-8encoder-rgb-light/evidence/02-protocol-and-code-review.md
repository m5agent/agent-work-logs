# Unit 8Encoder RGB protocol and code review

Sources:
- Official UIFlow2 driver `m5stack/uiflow-micropython` `m5stack/libs/unit/encoder8.py`
  (`_ENCODER_RGB_START_REG = 0x70`, `_ENCODER_RGB_END_REG = 0x8A`,
  `_ENCODER_TOTAL_LED = 9`, `set_led_rgb` writes `0x70 + channel*3` with
  `rgb.to_bytes(3, "big")`).
- Device Service Unit catalog `/api/v1/units/8encoder` (checked 2026-12-30):
  RGB `0x70..0x8A, 3 RGB bytes per LED, 9 total`.
- ESP32SIM QEMU Unit model (`patches/qemu-m5stack-peripherals/0035-unit-i2c-controls.patch`,
  `CONTROL_ENCODER8` write handling for `0x70..0x8a` and read snapshot).

| Item | Vendor driver / model | PR implementation | Result |
| --- | --- | --- | --- |
| RGB register block | 0x70..0x8A, 9 x 3 bytes | `M5STACK_8ENCODER_REGISTER_RGB=0x70`, `0x70 + (channel_-1)*3` (`light/m5stack_8encoder_light.cpp:7,25`) | match |
| Channel count | 9 LEDs | `cv.int_range(min=1, max=9)` in `light/__init__.py` | match |
| Byte order | R,G,B via big-endian 24-bit value | `data = {red, green, blue}` written with `write_register` | match |
| Brightness / gamma | ESPHome `current_values_as_rgb` applies brightness and configured gamma (default 2.8) | same helper | consistent |
| I2C transaction | register pointer + 3 data bytes | `I2CDevice::write_register(reg, data, 3)` | match |
| Duplicate validation | one light per hub/channel | local `unique_platform_key` with keys `(m5stack_8encoder_id, channel)` | match |
| Failure path | none specified | warning log when `write_register` fails | acceptable |

No changes were made to the hub, sensor, or binary_sensor C++ implementation;
the diff against base `feat-unit-8encoder @ a0ee50d78f660ffa436e75ed16c1fbd50924caf5`
contains only the new light platform, test YAML, and config tests.

# Roller485 protocol cross-check

Public sources used:

- Unit internal firmware: `m5stack/M5Unit-Roller485-Internal-FW@7216b24a264ee406c5c02942a7fe9b3cdaba732b`
  - `Core/User/i2c/i2c_protocol.c` (I2C register read/write path)
  - `Core/User/i2c/i2c_ex.c` (slave TX buffer; `I2C_RECEIVE_BUFFER_LEN = 600`)
  - `Core/User/sys/mysys.h` (`SYS_STANDBY/RUNNING/ERROR`, `MODE_SPEED..MODE_POS_SPEED`,
    `ERR_OVER_VOLTAGE/ERR_STALLED/ERR_OVER_VALUE`)
- Vendor Arduino library: `m5stack/M5Unit-Roller@90c84dd21a8e46a9e50406ced25407e94666a11a`
  - `src/unit_roller_common.hpp` (register defines, `I2C_ADDR 0x64`, units)
  - `src/unit_rolleri2c.cpp` (read/write transfers, stall reset, RGB order, modes)
- UIFlow2 MicroPython driver: `m5stack/uiflow-micropython` `m5stack/libs/unit/roller485.py`
  (speed/position/current setters multiply the user value by 100 and unpack `<i`)

## Register map

| Register | Size | Component use | Firmware/library |
| --- | --- | --- | --- |
| 0x00 | 1 | motor output 0/1 | `I2C_OUTPUT_REG`, `motor_output` |
| 0x01 | 1 | mode 1..4 | `I2C_MODE_REG`, `MODE_SPEED..MODE_DIAL` |
| 0x0B | 1 | write 1 to clear stall | `I2C_RESET_STALLED_PROTECT_REG` |
| 0x0C | 1 | system status | `I2C_SYS_STATUS_REG`, `sys_status` (0/1/2) |
| 0x0D | 1 | error bits | `I2C_ERROR_CODE_REG` (bit0 OV, bit1 stall, bit2 over value) |
| 0x0F | 1 | stall protection 0/1 | `I2C_STALL_PROTECTION_REG` |
| 0x12 | 1 | RGB brightness 0..100 | `I2C_RGB_BRIGHTNESS_REG` |
| 0x20 | 4 LE | position max current | `I2C_POS_MAX_CURRENT_REG` |
| 0x30 | 4 | B, G, R, mode | `I2C_RGB_REG`; mode at `I2C_RGB_REG + 3` |
| 0x34 | 4 LE | VIN (0.01 V) | `I2C_VIN_REG`; display uses `vol_lpf / 100.0` |
| 0x38 | 4 LE | MCU temperature (deg C) | `I2C_TEMP_REG` |
| 0x3C | 4 LE | encoder/dial count | `I2C_DIAL_COUNTER_REG` |
| 0x40 | 4 LE | speed target (0.01 rpm) | `I2C_SPEED_REG`; `setpoint = value / 100.0` |
| 0x50 | 4 LE | speed max current | `I2C_SPEED_MAX_CURRENT_REG` |
| 0x60 | 4 LE | actual speed | `motor_rpm * 100` |
| 0x80 | 4 LE | position target (0.01 deg) | `I2C_POS_REG`; `set_pos_point_legacy_cdeg` |
| 0x90 | 4 LE | actual position | `get_legacy_position_cdeg()` |
| 0xB0 | 4 LE | current target (0.01 mA) | `I2C_CURRENT_REG`; `current_point / 100.0` |
| 0xC0 | 4 LE | actual current | `ph_crrent_lpf * 100` |
| 0xFE | 1 | firmware version | `I2C_FIRMWARE_VERSION_REG` |

All component register addresses and sizes match the firmware and the Arduino
library. The component's `SCALE = 100.0` applies to speed, position, current and
voltage; temperature and encoder use 1.0. That matches the firmware's own
display/scaling code and the UIFlow2 driver.

## Multi-byte reads

The component reads 0x00..0x0F in one 16-byte transfer (`SETTINGS_LEN`).
The firmware read path for `rx_data[0] <= 0x0F` prepares
`0x0F - rx_data[0] + 1 = 16` bytes (`i2c_protocol.c`), and
`i2c1_set_send_data()` copies up to `I2C_RECEIVE_BUFFER_LEN = 600` bytes
(`i2c_ex.c`). A 16-byte read is therefore inside the firmware contract; the
vendor Arduino library's one-register-at-a-time reads do not contradict it.

## RGB ordering and mode

The component writes `{B, G, R, 1}` at 0x30 on the first write per connection and
B/G/R only afterwards. The firmware maps 0x30/0x31/0x32 to blue/green/red and
0x33 to `rgb_show_mode` (1 = user-defined), and the Arduino library writes the
same B/G/R order. The component's 4-byte first write is therefore equivalent to
`setRGB(...)` + `setRGBMode(ROLLER_RGB_MODE_USER_DEFINED)`.

## Units and mode numbers

- `roller_mode_t`: SPEED=1, POSITION=2, CURRENT=3, ENCODER/DIAL=4; the component's
  select lists exactly these four options.
- The V4 firmware source also has `MODE_POS_SPEED = 5` and accepts any
  `rx_buf[1] < MODE_MAX (6)` on I2C. The component does not expose mode 5 and
  ignores it in `read_settings_()` (mode > option count). This is a completeness
  gap, not a mismatch for modes 1..4.

## What this cross-check does not prove

- FOC motor behaviour, current/temperature under load, stall trip and mechanical
  recovery are not modelled by the Unit model and were not measured.
- The RS485 frame layer is not used by the component.

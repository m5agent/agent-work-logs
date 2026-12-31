# Protocol and code review

## References

- m5stack/esphome PR head `b256731674786f39df87e0b754bad425ee19524d`.
- Official M5GFX `Panel_TM1680` driver (`src/lgfx/v1/panel/Panel_TM1680.hpp` and `.inl`) in the local M5Stack Arduino installation.
- CoreMatrix product documentation: TM1680 7-bit I2C address 0x72, SDA=GPIO0, SCL=GPIO1, LED matrix rail gated by M5IOE1 `PYB_LEDS_EN` (IO4, pin number 3).
- Local Device Service peripheral catalog `/api/v1/devices`: `corematrix` profile, esp32sim backend, 16x16 white LED matrix, driver TM1680.

## Protocol comparison

| Item | Official M5GFX / docs | PR implementation | Result |
| --- | --- | --- | --- |
| I2C target | 0x72, SDA G0, SCL G1 | 0x72 in probe, I2C bus GPIO0/GPIO1, 100 kHz | Match |
| Frame transaction | 0x00 RAM address byte + 32 data bytes | `frame_[33]`; `frame_[0]` stays 0; 32 data bytes written in one `write()` | Match |
| Row/column layout | `sendbuf[1 + py * 2 + xb]` | `frame_[1 + y * 2 + x / 8]` | Match |
| Pixel bit order | `1 << ((bit > 3) ? (bit & 3) : (4 + bit))` = `1 << ((x & 7) ^ 4)` | `1U << ((x & 7) ^ 4)` | Match; virtual frame pixel sets match |
| Init commands | 0x80 (sys disable), 0xA4 (COM 16 NMOS), 0x98 (RC master), 0x81 (sys enable), PWM duty, 0x83 (LED on) | `{0x80,0xA4,0x98,0x81,0x82}` then frame then `{0xB0+duty-1,0x83}` | Equivalent; LED blanked before RAM write, model rendered frames |
| Duty range | 0xB0..0xBF = 1/16..16/16 | `ceilf(level * 16)` clamped 0..16, sent as 0xB0+duty-1 | Match; 1.0 bright, 0.5 dim, 0 off |
| Brightness 0 | LED off command | `{0x82,0x80}` then `power_switch->turn_off()` | Match; frame black, switch state 0 |
| Power control | M5IOE1 IO4 enables matrix rail | `power_switch` switch toggled inside `set_level()` cold start/zero | Mechanism works when switch drives M5IOE1 pin 3; never called without manual `set_level()` |
| `set_hex` | 32-byte row-major MSB-first input | validates length and hex before drawing; `draw_pixel_at` applies mapping | Match; invalid returns false, valid patterns rendered |

## Findings

### 1. Missing DOMAIN constant (must fix)

`esphome/components/m5stack_tm1680/__init__.py` defines `CODEOWNERS`, `DEPENDENCIES`, and the namespace but no `DOMAIN`. `script/ci-custom.py m5stack_tm1680` fails with:

`lint: Component is missing the DOMAIN = "m5stack_tm1680" constant. Add it in alphabetical order with the other component metadata...`

CI `Run script/ci-custom` reports the same line for this file, and the CI pytest `test_every_component_defines_its_domain` failure list includes `m5stack_tm1680`.

### 2. Default configuration leaves the matrix dark (must clarify/fix)

`MatrixDisplay::setup()` only fills `frame_` with 0xFF; `duty_` remains 0. `flush_()` returns `true` without writing when `!this->duty_`. `set_level()` is the only place that turns on `power_switch` and writes init commands. `display.py` exposes no config option or automation for level, and the PR example does not call `set_level()`. In addition, the example `power_switch` is an optimistic template switch with no `turn_on_action`; on CoreMatrix the TM1680 supply is controlled by M5IOE1 IO4, so the example does not power the panel.

Virtual-device evidence: with `power_switch` correctly wired to a GPIO switch on M5IOE1 pin 3, the display lambda drew a 6-pixel pattern for 7 s before any `set_level()` call and the captured 16x16 frame stayed all black. Calling `set_level(1.0)` immediately powered the rail and produced the expected 6-pixel pattern. Suggest either initializing at a documented default level in `setup()`/first update, or exposing/documenting the level control and updating both the example and the power switch wiring to M5IOE1 pin 3.

### 3. Minor notes

- `on_shutdown()` only turns off the optional power switch; it does not send LED_OFF/SYS_DIS. Not tested on hardware.
- `set_level()` ignores the return value of the off command; only the cold-start init/PWM writes are checked.
- All TM1680 command bytes are sent in single multi-byte I2C transactions. The emulator model and the existing CoreMatrix IDF probe use the same pattern; hardware waveform behavior is NOT RUN.

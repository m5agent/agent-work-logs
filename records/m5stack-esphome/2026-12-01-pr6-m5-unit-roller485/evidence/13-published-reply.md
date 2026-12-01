Thanks for the component. I reviewed the implementation against the published
`M5Unit-Roller485-Internal-FW` V4 source and the `M5Unit-Roller` Arduino library, and ran it
on a CoreS3 virtual device with a Roller485 on PORT.A.

**Conclusion:** no blocking defect found in the register map, scaling, or command paths.

**Evidence level:** `virtual-device validation` (CoreS3 QEMU + Roller485 Unit model on
PORT.A), plus `host-level test` and `code-level verification`. Hardware validation is
`NOT RUN`.

What was executed:

- Host tests: `script/cpp_unit_test.py m5_unit_roller485` → 22/22 PASS, covering restore
  modes, reconnect, failed writes, LED ordering, status strings and target scaling.
- Component build: `script/test_build_components.py -c m5_unit_roller485 -t esp32-idf` →
  `1 passed, 0 failed`; `esphome config` on the probe is valid.
- CoreS3 boot: bus scan finds `0x64`, `Firmware version: 3`,
  `setup() finished successfully!`, no `Communication failed` over the run.
- Commands observed from the guest by reading the unit registers back over the same I2C bus:
  - speed mode: `0x00=1`, `0x01=1`, `0x40=150000` (1500.00 rpm), `0x50=80000` (800.00 mA);
  - position mode: `0x01=2`, `0x80=9025` (90.25°), `0x20=60000` (600.00 mA);
  - LED: `0x10=0x64` (brightness 100), `0x30..0x33 = 00 80 FF 01` (B/G/R = 0/128/255,
    user mode);
  - motor `0x00` 1→0 and stall protection `0x0F` 1→0; status text `Standby`, and
    `Running` after the motor was on and the stall reset was written.

The scaling matches the vendor protocol: 0.01 rpm / 0.01° / 0.01 mA / 0.01 V, raw °C for
temperature, and the 16-byte read of `0x00..0x0F` is supported by the firmware
(`i2c_protocol.c` prepares `0x0F - reg + 1` bytes; the slave buffer is 600 bytes).

Minor, non-blocking observations:

1. `0x33` is written only on the first LED write per connection (`led_mode_set_` is reset
   only in `connect_()`). The unit's own OLED menu can set `rgb_show_mode` back to 0, after
   which `light.turn_on` writes only B/G/R and the user colour will not show until the ESP
   reconnects or reboots. Re-writing the 4-byte block, or reading `0x33` in
   `read_settings_()`, would close this.
2. The V4 firmware also has `MODE_POS_SPEED = 5` and accepts any mode `< 6` on I2C; the
   select exposes 1–4 and `read_settings_()` ignores `> 4`. If mode 5 is not meant to be
   user-visible, a short comment would help; otherwise it needs a fifth option.
3. `MULTI_CONF = True` with default `0x64`: two hubs at the default address still pass
   `esphome config` but would drive the same unit. The component does not expose the unit's
   `0xFF` address-change register, so a note that multiple units must be re-addressed first
   (or dropping `MULTI_CONF`) would avoid that trap.

Uncovered limits:

- No physical Roller485: motor spin/load, real stall trip and recovery, current/temperature,
  LED optics, OLED menu, and the RS485 frame/electrical layer are `NOT RUN`.
- The Unit model does not simulate motor physics; the virtual readback sensors were
  exercised at model defaults (0 rpm / 0° / 0 mA, 12 V, 30 °C), so non-zero scaling is
  covered by the host tests only.
- The model exposes no RGB QOM property; LED evidence is the guest raw register read-back
  above plus the host tests.
- `fault`/`system-state` are read-only fixtures, so only `Standby`/`Running` were observed;
  the other status strings are host-tested. The 0x0B stall-reset write is host-tested; its
  fault-clearing effect could not be observed on the model.

Could you add the YAML and a UART log from your CoreS3 hardware run, and state the unit
firmware version you tested (V3 or V4)? Mode 5 only appears in the V4 source.

One CI note: `script/build_codeowners.py --check` fails on the current `m5-dev` baseline
for many unrelated components already missing from `CODEOWNERS`; the new
`m5_unit_roller485` entry itself matches the generator output.

---

GitHub comment: https://github.com/m5stack/esphome/pull/6#issuecomment-7308199803

Fixed-commit record link is appended to the live comment after this record commit.

# Posted reply

- PR: https://github.com/m5stack/M5Unified/pull/478
- Comment: https://github.com/m5stack/M5Unified/pull/478#issuecomment-7940282837
- Posted at: 2026-12-22T06:49:35Z

---

Thanks for the PR. I reviewed head `f15d367` and the one-line change is correct.

**Conclusion**
- No blocking issues found. Adding `board_M5CoreMatrix` with `GPIO_NUM_4 / GPIO_NUM_6 / GPIO_NUM_7 / GPIO_NUM_8` to `_pin_table_port_bc` under `CONFIG_IDF_TARGET_ESP32C61` fixes the `-1` pin values reported in #476.
- The column order (`pB p1, p2, pC p1, p2` = Port B IN/OUT, Port C RX/TX) matches the existing ESP32 rows and the existing CoreMatrix `_pin_table_mbus` row (M-Bus pin4/10/15/16 = G4/G6/G7/G8).
- Schematic cross-check agrees: M5GO Bottom A014 J4 pin4/10/15/16 = G36/G26/G16/G17, and CoreMatrix V0.7 JP3 pin4/10/15/16 = G4/G6/G7/G8, giving Port B IN=G4, Port B OUT=G6, Port C RX=G7, Port C TX=G8.
- On ESP32-C61 (no DAC), G6 is a digital output on this path; M5Unified's pin table does not encode DAC capability, so this does not affect the added row.

**Evidence level**
virtual-device validation (esp32sim CoreMatrix profile) + code-level verification. Hardware validation is NOT RUN.

**Reproduction steps and code location**
- Modified location: `src/M5Unified.inl`, `_pin_table_port_bc`, `CONFIG_IDF_TARGET_ESP32C61` branch (base `f4a00e4` has this branch empty, so CoreMatrix falls through to `board_unknown` `255`/`-1`).
- Built the PR head with arduino-cli 1.6.0, platform `m5stack:esp32` 3.3.10-a, FQBN `m5stack:esp32:m5stack_corematrix`, with M5GFX `504242a`, and ran a minimal probe on the virtual `corematrix` device (esp32sim, 16 MiB flash): after `M5.begin()`, serial output was `BOARD 152`, `PORTB in=4 out=6 PORTC rxd=7 txd=8`, `MBUS 4=4 10=6 15=7 16=8`.
- The pre-patch state on the same profile returned `-1` for all four Port B/C pins in the related #476 validation.
- Upstream checks on head `f15d367`: 36/36 success, including `esp32c61 (IDF 6.1)` and `m5stack:esp32:m5stack_corematrix`.
- Details, build hashes and serial evidence: https://github.com/m5agent/agent-work-logs/blob/c8e5cd412df8b10292531c1c503090e330390e22/records/m5unified/2026-12-22-pr-478-corematrix-m5go-portbc/README.md

**Not covered**
- Hardware validation is NOT RUN: no physical CoreMatrix with M5GO Bottom was tested, so electrical behavior and actual Port B/C GPIO/UART communication remain unverified. The virtual run only verifies the M5Unified pin table values.

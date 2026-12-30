# m5stack/M5Unified PR #381 summary

- URL: https://github.com/m5stack/M5Unified/pull/381
- Title: `CoreS3 / Core2 v1.1: keep the PMIC on when the 5 V output comes up on a weak USB supply`
- Author: `ainyan03`
- State: `MERGED`
- Merged at: `2026-09-30T08:45:30Z`
- Merge commit: `ec073a14398a548df5bc237e489f7da5d09f68da`
- Changed files: `src/utility/Power_Class.hpp`, `src/utility/Power_Class.inl`

## What the PR changes

- On CoreS3 family, before `BUS_OUT_EN` (AW9523 P0_1) goes 0 -> 1, precharges BUS_OUT with
  growing short pulses (~10 ms, 8 pulses) so the inrush does not pull the AXP2101 DCDC
  under-voltage.
- On CoreS3 family and Core2 v1.1, disables AXP2101 DCDC1-5 under-voltage power-off
  (`Axp2101.bitOff(0x23, 0x1F)`) in `begin()`; DCDC over-voltage and VSYS under-voltage
  (VOFF) stay enabled.
- Adds the same precharge to M5GFX board detection in m5stack/M5GFX#319.

## Relevant current M5Unified main lines (master @ 9aac9ffe76ad186583d9a155dc45bb98e551976c)

- `src/utility/Power_Class.inl:1016`: `_core_s3_aw9523_bit(0x03, 0b10000000, true); // SY7088 BOOST_EN`
- `src/utility/Power_Class.inl:1019`: `Axp2101.bitOff(0x23, 0x1F); // DCDC1-5 UVP power-off disable`
- `src/utility/Power_Class.inl:1636`: `_core_s3_bus_precharge(uint8_t port0_off)` precharges P0_1 `BUS_OUT_EN`
- `src/utility/Power_Class.inl:1675`: `port1_bitmask_boost = 0b10000000; // BOOST_EN`

## Relation to StackChan firmware

StackChan firmware is ESP-IDF based and implements its own `Pmic`/`Aw9523` classes; it does
not reference or link M5Unified. Therefore PR #381 does not change the `Aw9523` constructor
sequence in `m5stack/StackChan` that raises `BOOST_EN` (AW9523 P1_7) together with the
direction configuration. The Zenn investigation's fix targets `BOOST_EN` soft-start, which
is a different edge from the `BUS_OUT_EN` precharge added by this PR.

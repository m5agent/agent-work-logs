# Rebuild the virtual-device check

These YAMLs are ESPHome configs for a CoreS3 (ESP32-S3, esp-idf) with the
PR's `m5_unit_byte` component at head `0431f731941edcd23217c2353d25747d148b76c0`.

- `byteswitch-cores3.yaml`: `model: byteswitch` (default 0x46), auto colours
  green/red, eight binary sensors, indicator light on `led: indicator`.
- `bytebutton-cores3.yaml`: `model: bytebutton` (default 0x47), eight binary
  sensors, `led: 0` red and `led: indicator` blue lights.

Both configs add diagnostic `interval` lambdas that log channel states and read
back LED mode/brightness/user RGB over the same I2C bus. Build with
`esphome compile <yaml>` from the PR checkout.

`run_virtual.py` creates `esp32sim` sessions on the Device Service with the
`byteswitch` or `bytebutton` Unit model attached to `cores3` PORT.A and records
the serial logs. Set `DEVICE_SERVICE_API` to the Device Service `/api/v1` base
URL and `ESPHOME_BUILD_ROOT` to the directory holding the build outputs (the
default layout is `$ESPHOME_BUILD_ROOT/.esphome/build/<name>/build/firmware.factory.bin`).
esp32sim Unit inputs are fixed at session creation, so each state bitmap is a
separate short session.

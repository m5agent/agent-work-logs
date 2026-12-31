# Configuration validation

Environment: ESPHome 2026.11.0-dev from PR worktree at `b256731674786f39df87e0b754bad425ee19524d`.

## Probe config

Command: `esphome config code/probe.yaml`

Result: `INFO Configuration is valid!`

The probe config uses:

- `esp32.board: esp32-c61-devkitc1-n8r2`, `flash_size: 16MB`, `framework.type: esp-idf`.
- I2C bus `sda: GPIO0`, `scl: GPIO1`, `frequency: 100kHz`.
- `m5ioe1` component at address 0x4F with `reset: false`.
- `switch: platform: gpio`, `id: matrix_power`, pin `m5ioe1_id: ioe`, `number: 3`, mode output.
- `display: platform: m5stack_tm1680`, `id: matrix`, `address: 0x72`, `power_switch: matrix_power`, `update_interval: 1s`, `auto_clear_enabled: false`.
- `on_boot` phases driving `set_level()`, display lambda patterns, and `set_hex()`.

## Component config runner

Command: `script/test_build_components.py -e config -c m5stack_tm1680 -t esp32-idf`

Result: `Test Summary: 1 passed, 0 failed`.

The PR's own `tests/components/m5stack_tm1680/common.yaml` and `test.esp32-idf.yaml` were validated by this runner.

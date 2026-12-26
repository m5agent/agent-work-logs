# Rebuild

The review used the PR head checkout of `m5stack/esphome` (`386344518192be75120c8660d9893ff173325fcd`)
on its `m5-dev` base `e373ddcfe19e00bdc3915162489988971fc1f1ae`.

Minimal YAML used for the two failing platform checks:

```yaml
esphome:
  name: pr13test
esp32:
  board: esp32dev
  framework:
    type: esp-idf
i2c:
  id: i2c_bus
  sda: 2
  scl: 1
m5_unit_roller485:
  id: roller
  i2c_id: i2c_bus
number:
  - platform: m5_unit_roller485
    speed_ki:
      name: Speed Ki only
```

Replace the `number:` block with:

```yaml
button:
  - platform: m5_unit_roller485
    restore_pid:
      name: Restore PID only
```

then run `python -m esphome config <file>` with the repository root on `PYTHONPATH`.

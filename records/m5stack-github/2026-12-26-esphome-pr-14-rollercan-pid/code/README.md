# 复现说明

在工作区检出 `m5stack/esphome` PR #14 head `de2b39d3bece9d0399162826ead05eac9673bb0b`
（base `m5-dev @ e373ddcfe19e00bdc3915162489988971fc1f1ae`，仓库版本 `2026.11.0-dev`）。

```bash
# 配置校验：PID number
PYTHONPATH=. python -m esphome config pid-number.yaml

# 配置校验：restore_pid button
PYTHONPATH=. python -m esphome config pid-button.yaml

# host 单测
script/cpp_unit_test.py m5_unit_rollercan

# 组件构建
script/test_build_components.py -c m5_unit_rollercan -t esp32-idf

# 不含 number/button 平台的最小探针固件编译
PYTHONPATH=. python -m esphome compile rollercan-probe.yaml
```

`pid-number.yaml` 需包含 `number: - platform: m5_unit_rollercan`（如 `speed_kp`）；
`pid-button.yaml` 需包含 `button: - platform: m5_unit_rollercan`（`restore_pid`）。
`rollercan-probe.yaml` 为 `m5stack-cores3` + `esp32-idf`，I2C `sda: 2, scl: 1`，
hub + sensor/text_sensor/switch/select/light，不包含 number 与 button 平台。

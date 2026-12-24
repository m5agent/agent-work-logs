# Repro commands

## 1. Configuration check (ESPHome 2026.12.2)

```bash
esphome -s stopwatch_repo allen1279960730/esphome-yaml \
  -s stopwatch_ref StopWatch \
  -s stopwatch_component_repo allen1279960730/esphome \
  -s stopwatch_component_ref feat-stopwatch \
  config examples/hmi/stopwatch-hmi.factory.yaml
```

## 2. Full build (ESPHome 2026.12.2, ESP-IDF 5.5.6)

```bash
esphome -s stopwatch_repo allen1279960730/esphome-yaml \
  -s stopwatch_ref StopWatch \
  -s stopwatch_component_repo allen1279960730/esphome \
  -s stopwatch_component_ref feat-stopwatch \
  compile examples/hmi/stopwatch-hmi.factory.yaml
```

## 3. Virtual StopWatch session

1. Upload `examples/hmi/.esphome/build/m5-stopwatch/build/firmware.factory.bin` through the local Device Service artifact upload API.
2. Import it for `device_id=stopwatch`, create a session with `runtime=esp32sim`, wait for running and `setup() finished successfully`.
3. Read console serial and `frame.png`; inject touch input at the launcher arrows and center (`kind=touch`).
4. Stop each session with `?purge=0` to retain history.

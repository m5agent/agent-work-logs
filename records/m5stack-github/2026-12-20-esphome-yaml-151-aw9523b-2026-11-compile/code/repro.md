# Reproduction

Environment: macOS arm64 host, Python 3.13 venvs:
- ESPHome 2026.11.3 (ESP-IDF 5.5.6)
- ESPHome 2026.12.1 (ESP-IDF 6.1.1)

Minimal config `test.yaml` uses external component `github://m5stack/esphome@feat-aw9523b`
(`components: [aw9523b]`) and one AW9523B input pin.

```bash
# Reproduce failure on ESPHome 2026.11.3 (resolves feat-aw9523b HEAD b71965a7)
esphome compile test.yaml   # exit 1, aw9523b.cpp:173-174 no member named 'input_'

# Fix path A: upgrade to ESPHome 2026.12.1
esphome compile test.yaml   # exit 0, Successfully compiled program

# Fix path B: stay on ESPHome 2026.11.3 and pin compatible full commit SHA
# test-pinned.yaml source: github://m5stack/esphome@e089874e737a3450c63f8a9ea9349a00c8d6022a
esphome compile test-pinned.yaml  # exit 0, Successfully compiled program
```

Root cause: `feat-aw9523b` HEAD `b71965a782ff3c52e6873ea10169212400b3d158` (2026-12-17,
`[aw9523b] Adapt to ESPHome 2026.12.0`) uses `GpioExpanderInputs::input_[]` provided by
ESPHome 2026.12.x `gpio_expander/cached_gpio.h`; ESPHome 2026.11.3 does not define
`GpioExpanderInputs` or `input_`, so the same source fails to compile.

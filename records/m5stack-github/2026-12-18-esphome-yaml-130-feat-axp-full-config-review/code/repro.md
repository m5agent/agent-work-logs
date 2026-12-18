# Reproduction steps

Environment: ESPHome 2026.12.1 in a Python 3.13 venv; ESP-IDF 6.1.1; macOS arm64.

```bash
# 1. Obtain the attachment from PR #130 comment 7829807413 as stickc-plus.yaml.
# 2. Replace the three bullet placeholders (api.encryption.key, ota.password,
#    wifi.ap.password) with local secret values; code/stickc-plus.yaml archives the
#    same config with !secret references instead.
esphome config stickc-plus.yaml
esphome compile stickc-plus.yaml
```

Expected:

- `esphome config` reports `Configuration is valid!` (and prints the external `const`
  override notice when `const` is kept).
- `esphome compile` succeeds; factory.bin is 1,067,120 bytes with the test secrets used
  for this record (hash changes with secrets).
- Removing `const` from `external_components.components` still validates.
- Removing the logger change is the main build; adding `logger: level: VERBOSE` is the
  ordering evidence variant.

Virtual-device check (local Device Service, endpoint omitted):

- Upload `firmware.factory.bin` as an artifact, create a merged firmware record for
  `stickc-plus`, create a session, wait for `running`.
- Read console serial and `frame.png`.
- Expect I2C devices `0x34`, `0x51`, `0x68`; AXP192 LDO2 3300 mV / LDO3 3000 mV /
  LDOIO0 3000 mV; MPU6886 accel z≈9.801 m/s²; BM8563 readable; PDM microphone started;
  first frame 135x240 test card SHA-256
  `d09af908a418a73977e9c8722bf163aeae223851b9a6fbd38093451be0a222e8`.
- Stop sessions with `purge=0` after collecting evidence.

# Reproduction steps

Environment: ESPHome 2026.12.1 in a Python 3.13 venv; ESP-IDF 6.1.1; macOS arm64.

```bash
# 1. Download attachment from PR #130 comment 7899513480 as stickc-plus.yaml
#    (requires no edits; it uses !secret references).
# 2. Create a local secrets.yaml with dummy values for:
#    wifi_ssid, wifi_password, api_encryption_key (base64 32 bytes),
#    ota_password, ap_password.
esphome config stickc-plus.yaml
esphome compile stickc-plus.yaml
```

Expected:

- `esphome config` reports `Configuration is valid!` and no
  "External components are overriding built-in components" notice.
- `esphome compile` succeeds; factory image size/hash vary only with secrets.
- Generated main.cpp sets `ha_time_synced` false (restore_value: no) and registers the
  on_time_sync lambda on `ha_time`.

Virtual-device check (local Device Service, endpoint omitted):

- Upload `firmware.factory.bin` as an artifact, compose merged firmware for
  `stickc-plus`, create an esp32sim session, wait for `running`.
- Read console serial and `frame.png`: I2C 0x34/0x51/0x68; AXP192 LDO2 3300 mV /
  LDO3 3000 mV / LDOIO0 3000 mV; `Setup display took 395ms`; first frame 135x240 test card
  SHA-256 `d09af908a418a73977e9c8722bf163aeae223851b9a6fbd38093451be0a222e8`.
- Home Assistant time-sync runtime is not exercised by this profile; stop with `purge=0`.

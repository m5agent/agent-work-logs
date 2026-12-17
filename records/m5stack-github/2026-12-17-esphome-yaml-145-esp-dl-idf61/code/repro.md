# Reproduction

Environment: ESPHome 2026.12.1 (Python 3.13 venv), ESP-IDF 6.1.1, ESP32-S3 target.

```bash
gh repo clone m5stack/esphome-yaml /tmp/esphome-yaml-145
cd /tmp/esphome-yaml-145
git checkout 22e74eb9d3df5ecc193762bba4552cfa5510ca97
mkdir -p /tmp/esphome-145-build
# Copy examples/voice-assistant/atom-voices3r-satellite.factory.yaml and point
# its !include ../../common/atom-voices3r-satellite-base.yaml at the repo path.
esphome config issue145.yaml
esphome compile issue145.yaml   # FAIL, exit 1
```

The failure appears in the espressif__esp-dl component compile:

```text
managed_components/espressif__esp-dl/dl/dl_define.hpp:183:5: error: 'uint32_t' does not name a type
  183 |     uint32_t latency; /*!< module latency */
```

Candidate fix verified locally (not pushed): make a copy of
`common/atom-voices3r-satellite-base.yaml` and apply two edits:

1. Remove the `esp32.framework.components` block pinning
   `espressif/esp-dl==3.3.15`.
2. Change `external_components` source from
   `github://n-IA-hane/esphome-audio-stack@v2026.11.0`
   to `github://n-IA-hane/esphome-audio-stack@v2026.12.1`.

Then point the factory config's `!include` at the edited base file and run:

```bash
esphome config issue145-fixed.yaml
esphome compile issue145-fixed.yaml   # PASS, exit 0
```

The fixed build resolves ESP-SR 2.6.2, ESP-DL 3.3.13 and the audio-stack
`esp_dl_compat` component (which adds `-include stdint.h` to ESP-DL C++ units on
IDF >= 6). Note `esphome: build_flags` cannot be used for this: ESPHome 2026.12.1
ignores non `-D`/`-W`/`-Wl` flags for native ESP-IDF builds.

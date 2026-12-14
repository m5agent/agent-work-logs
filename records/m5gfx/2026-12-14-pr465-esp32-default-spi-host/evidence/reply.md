Thanks. I reproduced the default-host flip on ESP-IDF 6.1 and checked both changed sites; I do not see a blocking issue.

**Evidence class:** virtual-device validation (esp32sim) plus code-level verification. Not hardware validation.

**Runtime, same probe app, two library revisions**
- ESP-IDF v6.1 (`fff9895c`, xtensa-esp-elf 15.2.0), M5GFX as an IDF component for `esp32` at develop `67464f7` and this head `3ad8c56`, run on the local Device Service `atom-echo` profile (ESP32-PICO-D4, `esp32sim`).
- The app prints `Bus_SPI::config_t{}.spi_host`, calls `Bus_SPI::init()` with the default config on SCLK 14 / MOSI 13 / MISO 12, then reads `GPIO_FUNC14/13/12_OUT_SEL_CFG_REG`:

| revision | `spi_host` | `init()` | out_sel 14/13/12 |
| --- | --- | --- | --- |
| develop `67464f7` | 1 (SPI2) | 1 | 256 / 256 / 256 |
| head `3ad8c56` | 2 (SPI3) | 1 | 63 / 65 / 64 |

- 63/65/64 are `VSPICLK_OUT_IDX` / `VSPID_OUT_IDX` / `VSPIQ_OUT_IDX`, and 256 is the HSPI IO_MUX path — the same register values you reported for pins 14/13. The pin-routing consequence is observable at runtime, not only as a constant.

**Both changed sites**
- `static_assert` on `Bus_SPI::config_t{}.spi_host`: 1 at develop, 2 at head (IDF 6.1). With `VSPI_HOST` undefined in the test TU the same split appears.
- Preprocessing the TU that actually includes `platforms/esp32/common.inl` (`lgfx_v1_platforms.cpp`): `default_spi_host = SPI2_HOST` at develop, `SPI3_HOST` at head.
- The diff matches upstream LovyanGFX#1036, and CI is green (37/37, including the Arduino-ESP32 4.0.0 build).

**Wider than Arduino 4.0.0**
In a plain ESP-IDF 6.1 build the compile command puts `esp_hal_gpspi/include` before `esp_hal_gpspi/esp32/include`, so `hal/spi_types.h` resolves to the generic header and `VSPI_HOST` is undefined there too. develop therefore selects SPI2 for every ESP32 IDF 6.1 build in this toolchain, not just under Arduino-ESP32; this PR restores the historical VSPI/SPI3 default. The `ESP_IDF_VERSION_MAJOR >= 5` gate also covers the same header layout if it appears in an IDF 5.x build.

**Arduino cross-check:** with Arduino-ESP32 3.3.13 (IDF 5.5), normal headers select SPI3 in both revisions (identical sketch size), while `#undef VSPI_HOST` makes develop select SPI2 and head select SPI3 — the same preprocessor behavior on the Arduino toolchain. The mainstream IDF 5.x path is unchanged.

**Not covered**
- No physical hardware.
- Arduino-ESP32 4.0.0 runtime: local arduino-cli only has 3.3.13, and CI only builds 4.0.0, so the Arduino global-`SPI` interaction is not re-run here; that part rests on your hardware result.
- The probe exercises `Bus_SPI::init()` and GPIO matrix registers, not a panel / `display.init()` / frame output.
- IDF 6.0/6.2 and non-ESP32 targets not run.

Record with build commands, preprocessed output and serial logs: https://github.com/m5agent/agent-work-logs/blob/dc44f6416aa3ff40652b290969c49bbbe2315dc0/records/m5gfx/2026-12-14-pr465-esp32-default-spi-host/README.md

# Release-note coverage vs merged PRs (0.3.0..develop)

- Range: tag `0.3.0` .. `develop` @ `91d3974b249fa4db277e1d0bd0592d2051df6b0a`
- Merge commits in range: 42
- PR numbers mentioned in the PR body: 33
- Merged PRs not mentioned: 9

| PR | Title | Author | Merged (UTC) | Files |
| --- | --- | --- | --- | --- |
| #396 | Sync develop with master (0.3.0) | @ainyan03 | 2026-11-06T00:26:08Z | 4 |
| #400 | board_spec: swap the StamP4XHub Grove9 and Grove10 switches | @ainyan03 | 2026-11-06T10:10:51Z | 2 |
| #422 | board_detect: fix unused-variable warnings when log level compiles out ESP_LOG args | @Junbo-Zheng | 2026-11-18T05:13:03Z | 2 |
| #433 | i2c: stop the build when the LP I2C FIFO depth is unknown | @ainyan03 | 2026-11-18T23:57:34Z | 1 |
| #434 | ci: build ESP32-C6 and ESP32-P4 with ESP-IDF 6.0.2 | @ainyan03 | 2026-11-19T01:36:49Z | 1 |
| #435 | build: require esp_driver_gpio / i2c / spi / dma on ESP-IDF 6 | @ainyan03 | 2026-11-19T02:24:24Z | 1 |
| #437 | CI: build the latest arduino-esp32 3.3 and 4.0 releases | @ainyan03 | 2026-11-20T11:27:47Z | 1 |
| #445 | board_spec: add product and schematic links for CoreMatrix, Chain Captain and PaperDIY | @ainyan03 | 2026-11-25T10:19:32Z | 5 |
| #446 | board_spec: indent the data embedded in the editor bundle | @ainyan03 | 2026-11-25T09:58:34Z | 2 |

## Classification

- #435: user-visible ESP-IDF 6 build fix (adds esp_driver_gpio/i2c/spi/dma to COMPONENT_REQUIRES); omitted from the **Build** section.
- #433: compile-time guard for an unknown LP I2C FIFO depth; no runtime change.
- #422: fixes unused-variable warnings when log arguments compile out.
- #396: sync merge, no content of its own.
- #400, #445, #446: board_spec catalog/tooling only.
- #434, #437: CI matrix changes only.

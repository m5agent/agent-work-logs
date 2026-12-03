# Unit C6L native firmware review

Virtual-device validation used the released MeshCore repeater v1.18.0 Unit C6L binary. The native board models the SSD1306 SPI OLED, the PI4IOE5V6408 expander and the wired SX1262 SPI device. The guest reached its repeater startup marker and rendered a nonuniform 64×48 image without resetting. The Device Service exported its session ZIP before stop.

The result covers boot and display. Board-level button behavior and LoRa packet exchange remain partial. RGB and audio remain planned.

- [Exact runtime and firmware](run.json)
- [Runtime implementation](https://github.com/m5agent/esp32sim/pull/8)
- [Device Service profile](https://github.com/m5agent/m5stack-esp-emulator/pull/371)
- [Firmware release](https://github.com/meshcore-dev/MeshCore/releases/tag/repeater-v1.18.0)

The service cutover and the reviewer mapping were installed while idle. The original MeshCore release drew a nonuniform frame with zero resets on the deployed worker. The timed button tap returned a runtime rejection and remains open. [Deployment evidence](deployment.json)

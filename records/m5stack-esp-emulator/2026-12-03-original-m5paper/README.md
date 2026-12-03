# Original M5Paper startup and light sleep

The original M5Paper has a dedicated ESP32 profile with an IT8951 e-paper SPI data plane, GT911 touch and a BM8563 and SHT30 on its I2C bus. Slow Draw v1.0.0 ships an application-only image. The virtual-device check preserved all application bytes and used a boot envelope built from Arduino-ESP32 2.0.17 and the matching PlatformIO board's partition layout.

The first model produced artwork and entered repeated RTC watchdog resets because the classic core lacked light sleep completion. Native light sleep now holds both cores, pauses the RTC watchdog when its firmware-controlled pause bit is set, and preserves core state on timer, EXT0 or level GPIO wake. The final virtual-device check produced readable 960×540 artwork with zero resets and emitted the application marker `SDWAKE cause=2` after a rocker press.

In the same runtime revision, the original Unit C6L MeshCore repeater image accepted its timed SYS KEY tap after the native GPIO expander gained a guest-time release. The reviewed sessions downloaded ZIP evidence before retained stop.

Battery ADC, EEPROM, physical e-paper waveforms, touch and RTC alarm wake remain outside the verification.

- [Firmware and runtime hashes](run.json)
- [Native runtime PR](https://github.com/m5agent/esp32sim/pull/10)
- [Device Service PR](https://github.com/m5agent/m5stack-esp-emulator/pull/373)
- [Original firmware release](https://github.com/bradmcnally/slowdraw/releases/tag/v1.0.0)

The deployed worker reproduced the M5Paper rocker wake and accepted the Unit C6L timed SYS KEY. Both firmware runs recorded zero resets. The reviewer mapping was installed after an idle backup. No affected versions remained pending. [Deployment evidence](deployment.json)

The isolated TimerCamera candidate booted the original factory AP image and configured OV3660 for JPEG at 320×240. The factory image reported no usable AP address and did not claim a frame after image injection. TimerCamera deployment remains unvalidated. [Partial check](timercamera-partial.json)

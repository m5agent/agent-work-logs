# Tough startup and touch replay

The reviewer could not resolve the Tough device code to an execution target. The simulator board reuses the Core2-class ILI9342C SPI path and adds CHSC6540 at I2C address 0x2E with GPIO39 IRQ. AXP192 LDO3 supplies the backlight. The ESP32 profile uses 16 MiB flash and 8 MiB PSRAM. The host catalog registers a native-only target.

The reviewed BIN matches the release artifact from the firmware author and the intake SHA-256 in the run receipt. Upload the file using Device Service artifacts, register it as merged firmware for `tough`, and start a session with the native runtime. Wait for a stable menu, then tap at framebuffer coordinates (240, 25). The screen changed from the 4.21 menu to “Scanning...”. Request the session evidence ZIP, then stop with purge disabled.

The captured display is rotated 180°. Serial reported absent external encoder and ES8388 hardware. This run verified startup and touch on the named BIN. Radio operation, network exchanges, expansion hardware and physical hardware validation were NOT RUN.

Rollback consists of restoring the previous runtime package and host catalog together.

## Resident replay

The host and fork changes merged as host PR #367 and esp32sim PR #4. After the existing review queue and sessions drained, the new Device Service package was applied with the previous launcher retained for rollback. The installed reviewer map resolved Tough to the native execution plan. A new session on the resident worker repeated the exact BIN boot and touch transition. The evidence archive was downloaded before stop, and the recorded firmware and runtime identities match the isolated replay.

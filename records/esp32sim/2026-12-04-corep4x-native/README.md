# Core P4X native emulator validation

The ESP32-P4 rev3 control passed dual-core boot and 32 MiB PSRAM read/write.
The native Core P4X board then booted the unmodified M5Stack Arduino display,
single-touch, multi-touch, RTC and battery documentation sketches. The
unmodified ESP-IDF UserDemo reached the LVGL startup screen and accepted a
touch to dismiss the USB PHY eFuse failure dialog.

| Scenario | Result |
| --- | --- |
| ESP-IDF v6.1 CPU and PSRAM control | PASS |
| Arduino board detection, 480 × 480 display, touch, RTC and battery | PASS |
| UserDemo UI startup and touch | PASS |
| UserDemo overall | PARTIAL, USB PHY eFuse write and Ethernet initialization failed |
| Arduino IMU | FAIL, guest reported IMU disabled |
| Physical hardware, browser runtime, Platform Device Service, microSD | NOT RUN |

[Report](report.md) · [Run metadata](run.json) · [Fixture hashes and replay observations](evidence/firmware-summary.json)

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

## Follow-up

Native virtual-device validation passed IMU detection and stationary
readings on the same firmware that originally reported IMU disabled.
UserDemo skipped the USB PHY prompt and reached the startup UI. Ethernet
initialization still reached the expected EMAC timeout.

[Follow-up report](follow-up.md) · [CPU samples](evidence/follow-up-cpu-summary.json) · [Guest evidence and hashes](evidence/follow-up-guest-summary.json)

## Review fixes

The corrected archive and interrupt status passed. The factory UserDemo
left-swipe replay verified Startup to Function in the native emulator.

[Review fixes and verification](review-fixes.md)

## Continuous touch

The native factory UserDemo opened Function on both continuous gesture
replays, returned to Startup on the reverse swipe, and stayed on Startup
on a tap. The sparse 40 ms diagnostic remained a limitation.

[Touch timing and verification](touch-follow-up.md)

## Touch deadline review

[Idle IRQ, reset, reverse replay and SMP verification](touch-deadline-review.md)

# Native Port A shared-bus validation

2026-12-04 · Code change · PARTIAL

Official UIFlow2 v2.5.5 on virtual Core2 and CoreS3 read all three existing Unit models in one session per board. On both boards, Joystick2 at 0x63 returned (1234, 2345) and button status 1. NCIR2 at 0x5A returned 31.25 °C object and 24.5 °C chip temperatures. 4Relay at 0x26 returned mode 1 and relay readback (0, 1, 0) after the guest switched relay 2.

Both sessions emitted `MATRIX_PASS`. Serial, framebuffer and controller-state evidence were collected before stop with `purge=0`. Service state was removed after stop. The modeled units reached the guest via the pin-routed I2C controller.

The expanded Unit models, PaHub channel routing, additional boards, and corresponding firmware matrix remain open.

[Report](report.md) · [Structured record](run.json)

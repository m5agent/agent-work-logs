# Native Port A shared-bus validation

Official UIFlow2 v2.5.5 on virtual Core2 and CoreS3 read all three existing Unit models in one session per board. On both boards, Joystick2 at 0x63 returned (1234, 2345) and button status 1. NCIR2 at 0x5A returned 31.25 °C object and 24.5 °C chip temperatures. 4Relay at 0x26 returned mode 1 and relay readback (0, 1, 0) after the guest switched relay 2.

Both sessions emitted `MATRIX_PASS`. Serial, framebuffer and controller-state evidence were collected before stop with `purge=0`. Service state was removed after stop. The modeled units reached the guest via the pin-routed I2C controller.

The expanded Unit models, PaHub channel routing, additional boards, and corresponding firmware matrix remain open.

## Reproduction

Build [esp32sim](https://github.com/m5agent/esp32sim/commit/0bc3accf1ba908c43624155ae0c3f52b4e6686cc) using the runtime bootstrap in the [host source](https://github.com/m5agent/m5stack-esp-emulator/commit/f5b9d6d48e92c30fefc71d0b2cc9c7c39d47072a). Use the isolated Device Service and the official merged Core2 and CoreS3 firmware described in the host's native Port A fixture. Submit the three fixture rows together on Port A with distinct instance identifiers. Run the three existing driver probes sequentially on I2C controller 0 using GPIO32/33 on Core2 and GPIO2/1 on CoreS3, then read the serial markers. The input fixtures are Joystick2 x=1234, y=2345, button pressed and NCIR2 object=31.25 °C, chip=24.5 °C.

## Checks

- Native CLI compile and parser tests passed.
- All 146 targeted Python tests passed with Node 22 and the CI LittleFS pin.
- Runtime coverage, peripheral catalog, QEMU profiles and snapshot checks passed.
- The first full-suite attempt encountered LittleFS dependency errors, then every affected module passed with the CI dependency pin.

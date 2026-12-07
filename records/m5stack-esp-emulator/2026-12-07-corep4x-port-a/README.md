# Core P4X native Port A Unit discovery

- Date `2026-12-07`
- Result `PASS` (virtual-device validation)
- Work type `code_change`
- Source [m5agent/m5stack-esp-emulator @ 850052a56](https://github.com/m5agent/m5stack-esp-emulator/blob/850052a5646e98931905b5fe911a0874acaa59cb/docs/evidence/2026-12-07-corep4x-port-a/summary.json)
- Environment Core P4X ESP32-P4 rev3, native esp32sim and an isolated Device Service

## Result

Core P4X Unit discovery returns HTTP 200. Joystick2 is the qualified Unit
on SDA GPIO18 and SCL GPIO16. The guest received a NACK without the Unit
and read the signed axes and pressed button with the Unit attached.

## Evidence

- [Report](report.md)
- [Run record](run.json)
- [Virtual-device summary](evidence/virtual-device-summary.json)

## NOT RUN

Browser guest attachment, other Units, physical hardware, power switching and
display rendering were outside this native I²C probe.

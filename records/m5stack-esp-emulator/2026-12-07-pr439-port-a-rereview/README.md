# Core P4X Port A independent review

- Date `2026-12-07`
- Work type `pr_review`
- Source [PR #439](https://github.com/m5agent/m5stack-esp-emulator/pull/439) at `850052a5646e98931905b5fe911a0874acaa59cb`
- Environment Core P4X ESP32-P4 rev3, native esp32sim and an isolated Device Service

## Result

The guest saw a NACK at address `0x63` with Port A empty. With Joystick2 attached, the same firmware read `x=1234 y=-2345 button=0`. Device Service discovery returned HTTP 200 and offered Joystick2 on GPIO18 SDA and GPIO16 SCL.

## Evidence

- [Review report](report.md)
- [Structured run record](run.json)
- [Redacted guest evidence summary](evidence/guest-summary.json)

## NOT RUN

Other Units, browser guest Unit attachment, display rendering, Grove power switching, and physical hardware were outside the native I²C probe.

# UIFlow2 download consent across guest reboot

- Date 2026-12-14
- Work type review follow-up and virtual-device validation
- Source [Device Service PR #486](https://github.com/m5agent/m5stack-esp-emulator/pull/486) and [esp32sim PR #76](https://github.com/m5agent/esp32sim/pull/76)
- Environment Chain Captain C160 profile, official UIFlow2 v2.5.5 base, isolated native Device Service

Consent remains active through an in-guest reboot of the same measured image.
The runtime publishes its boot generation and switch state on the private
control stream. A command that crosses a boot boundary is reconciled against
the runtime's observation. Measured executable Flash writes revoke consent.

- [Report](report.md)
- [Execution record](run.json)
- [Redacted audit](evidence/reboot-session-summary-redacted.json)
- [Guest reset probe](code/reset_guest.py)

# Live UIFlow2 push-download consent

- Date 2026-12-14
- Result PARTIAL overall. Chain Captain virtual-device download transport and consent controls PASS.
- Work type code change and virtual-device validation
- Source [Device Service PR #486](https://github.com/m5agent/m5stack-esp-emulator/pull/486) and [esp32sim PR #76](https://github.com/m5agent/esp32sim/pull/76)
- Environment Chain Captain C160 profile, official UIFlow2 v2.5.5, and an isolated Device Service

The creating Bearer credential can enable downloads while the guest runs. The guest
received HTTP 403 from the official download host after expiry of its simulated
DNS answer. Switching off restored denial for new connection attempts. A second
session started off. The audit recorded both changes and the broker retained its grant.

- [Report](report.md)
- [Execution record](run.json)
- [Redacted TCP audit summary](evidence/session-summary-redacted.json)
- [Guest probe](code/guest_probe.py)

Account-backed push, execution of a cloud-pushed program, and physical hardware are NOT RUN.

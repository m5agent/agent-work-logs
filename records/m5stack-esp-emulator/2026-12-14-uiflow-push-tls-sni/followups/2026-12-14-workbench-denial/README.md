# UIFlow2 push-download denial in Workbench

- Date 2026-12-14
- Result PASS for the virtual-device denial and desktop and phone hint. The broader push-download feature remains blocked on a verifiable bucket boundary.
- Work type Device Service and Workbench change
- Source [platform PR #486](https://github.com/m5agent/m5stack-esp-emulator/pull/486) and [runtime PR #76](https://github.com/m5agent/esp32sim/pull/76)
- Environment ESP32 Chain Captain C160 profile with official UIFlow2 v2.5.5 on an isolated Device Service

The port 443 attempt produced a policy denial and a Workbench hint. The existing MQTT grant remained effective. A separate coordinator observation showed OSS select a different bucket on a TLS connection to the download endpoint.

- [Report](report.md)
- [Execution record](run.json)
- [Bounded evidence](evidence/validation-summary.json)
- [Guest denial probe](code/guest_probe.py)

Account-backed push, enablement and physical hardware were NOT RUN.

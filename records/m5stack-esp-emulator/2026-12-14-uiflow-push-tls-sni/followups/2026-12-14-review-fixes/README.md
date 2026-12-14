# UIFlow2 Cloud Egress Review Follow-up

- Date 2026-12-14
- Result PARTIAL. Regression fixes and virtual-device default-off control passed. OSS SNI/Host agreement remains unverified.
- Work type code change and virtual-device validation
- Source [runtime PR 76](https://github.com/m5agent/esp32sim/pull/76) at `43eb1549d935e7b768acef93c6042bd25c4c188d`
  and [platform PR 486](https://github.com/m5agent/m5stack-esp-emulator/pull/486) at `6e3345721f261618810bec8496b90b23223fa08e`
- Environment Native Device Service, Chain Captain C160 and official UIFlow2 v2.5.5

The platform preserves the MQTT and WebREPL grants when the runtime argument budget fills.
The runtime rejects legacy ESNI and reserves two slots for direct TCP grants.
The stock registry keeps the OSS rule disabled. The matching-host OSS request returned
HTTP 403 and `AccessDenied`. The isolated guest retained its MQTT grant and refused the
disabled OSS destination.

- [Report](report.md)
- [Structured execution record](run.json)
- [Redacted evidence summary](evidence/validation-summary.json)
- [Guest test program](code/guest_probe.py)

Cross-bucket routing probes, an account-backed cloud push and physical hardware are NOT RUN.

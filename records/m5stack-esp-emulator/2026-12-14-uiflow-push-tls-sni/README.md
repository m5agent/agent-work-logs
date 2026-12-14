# UIFlow2 push-download TLS hostname check

- Date 2026-12-14
- Result PARTIAL overall. Virtual-device DNS, TLS, HTTP response and denial controls passed.
- Work type code change and virtual-device validation
- Source [esp32sim candidate](https://github.com/m5agent/esp32sim/tree/cd2f488fe330289b8b7304c8a04d43da1fb08983) and [Device Service candidate](https://github.com/m5agent/m5stack-esp-emulator/tree/837747959f3f7e892dc7e5e0aaeeb8d942deb6f7)
- Environment Chain Captain C160 profile, official UIFlow2 v2.5.5 and a separate loopback Device Service

The guest resolved the authorized download host, passed the TLS SNI check and received HTTP 403 for an
anonymous HEAD request. The service retained the first-flight decision and the four denial controls.
The official stock boot made an allowed TCP 1883 attempt to the existing MQTT host.

- [Report](report.md) gives the build, reproduction path, gate results and limits.
- [Execution record](run.json) identifies the tested firmware and runtime.
- [Evidence summary](evidence/session-summary.json) preserves bounded decision rows and original archive digests.
- [Guest probe](code/guest_probe.py) runs through the same-guest UIFlow2 programming endpoint.

Account-backed cloud push, downloading and running the pushed user program, and physical hardware are NOT RUN.

[Review follow-up](followups/2026-12-14-review-fixes/README.md) records the budget and capacity fixes and the default-off OSS policy.

[Workbench follow-up](followups/2026-12-14-workbench-denial/README.md) records the bucket-boundary finding and the virtual-device denial hint.

[Live consent follow-up](followups/2026-12-14-live-opt-in/README.md) records the owner-controlled runtime toggle and same-session HTTPS and denial evidence.

[Reboot consent follow-up](followups/2026-12-14-reboot-consent/README.md) records the boot-generation fence and retained consent replay.

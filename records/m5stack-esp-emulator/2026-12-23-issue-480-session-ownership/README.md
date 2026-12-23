# Device Service session ownership for issue #480

- Date `2026-12-23`
- Result PASS for virtual-device session ownership and credential rotation
- Work type `code_change`
- Issue [Device Service session ownership](https://github.com/m5agent/m5stack-esp-emulator/issues/480)
- Source [Platform commit `26cb56bd5fe1`](https://github.com/m5agent/m5stack-esp-emulator/commit/26cb56bd5fe16a9c5807833ecaf96690a550720d)
- Environment macOS arm64, native esp32sim, NanoC6, isolated Device Service

The original credential owned the session while it remained valid. A replacement
credential saw an empty list and received 404 for direct reads and teardown.
Retirement produced 401 for the original credential. The explicit administrator
exported evidence and stopped the guest. The worker reported zero active leases.

- [Report](report.md)
- [Structured run](run.json)
- [Virtual-device summary](evidence/native-summary.json)
- [Reproduction runner](code/check.py)
- [Final platform verification and pull request](follow-up.md)
- [PR #492 review fixes and rerun](followups/2026-12-23-pr492-review-fixes/README.md)

Physical hardware, browser WASM and the complete guest matrix were **NOT RUN**.

# Core P4X browser multi-touch

- Date `2026-12-05`
- Work type `code_change`
- Source `m5agent/esp32sim` at `4f0e12b00f33d77cc87c6c60b5069c79aa8b74cb`
- Environment Apple arm64, stable Rust, Chrome headless for virtual-device validation

Core P4X browser input can address the five CST3530 slots through the existing text ABI. Each pointer keeps its slot until release, cancellation, lost capture or teardown.

See the [validation report](report.md) and [machine-readable record](run.json).

Native Restart review follow-up passed on a virtual Core P4X. See the [follow-up report](report.md#native-restart-review-follow-up) and [protocol evidence](evidence/native-restart-summary.json).

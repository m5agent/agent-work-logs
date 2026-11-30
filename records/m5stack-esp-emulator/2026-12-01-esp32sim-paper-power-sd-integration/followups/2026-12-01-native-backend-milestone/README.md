# Native esp32sim backend milestone

- Date `2026-12-01`
- Result PASS for fork release and service source integration. PARTIAL for reviewer routing.
- Work type code change and staged Device Service qualification.
- Source `m5agent/esp32sim @ 4f6d17de` and `m5agent/m5stack-esp-emulator @ 1adf251d`.
- Environment ARM64 macOS and native virtual-device validation. The WASM checks used Chrome.

The published release gate passed relative to `447a0dcb`. A corrected repeat of the four PaperColor checks found an input and evidence mismatch in the earlier batch failures.

- [Technical report](report.md)
- [Run record](run.json)
- [PaperColor fixture replay](evidence/papercolor-fixture-recheck.json)
- [Watcher and paired legacy evidence](evidence/device-comparison.json)
- [Reviewer replay evidence](evidence/reviewer-comparison.json)

The record covers the software release and shadow qualification. No physical measurements are claimed.

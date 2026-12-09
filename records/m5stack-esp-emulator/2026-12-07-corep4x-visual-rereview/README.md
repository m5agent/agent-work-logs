# Core P4X visual re-review

- Date: 2026-12-07
- Result: FAIL for merge readiness, PASS for the scoped guest checks
- Work type: PR review
- Source: [Platform PR #430](https://github.com/m5agent/m5stack-esp-emulator/pull/430)
- Source versions: platform `6620559c`, model `d1abae48`, combined with #434 `4fa4ccde`
- Environment: macOS Apple M4, Chromium with Metal and separate no-WebGL context

The new shell runs the Core P4X reference guest and forwards touch in both
renderers. The fallback color selector also changes Cardputer, Cardputer-ADV
and CardputerZero. GitHub reports a conflict with the current platform base.
The combined scratch build works after regenerating the project snapshot.

- [Full report](report.md)
- [Structured receipt](run.json)
- [Measured geometry](evidence/geometry-summary.txt)
- [Browser receipt](evidence/browser-summary.json)
- [Check status](evidence/check-status.txt)

Physical hardware and the native service were outside the validation scope.
This record is retained locally under the review's push restriction.

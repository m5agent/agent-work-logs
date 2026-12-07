# Core P4X fallback and rear socket re-review

- Date · 2026-12-07
- Result · PASS for the browser shell and Core P4X Touch guest
- Work type · code change and virtual-device validation
- Source · [PR #430](https://github.com/m5agent/m5stack-esp-emulator/pull/430), [previous verification](https://github.com/m5agent/agent-work-logs/blob/e880c7a828716f2e95f763ecb9e67c9bf1a9e6c5/records/m5stack-esp-emulator/2026-12-07-corep4x-visual-model/README.md)
- Platform · `3cc91c32a92d6015c6f0592365e859ca71a561f2`
- Model · `b9351686340cdfa1a63111663a8effe147fdab27`
- Environment · Chromium 156 on macOS with Apple M4 Metal and WebGL disabled in separate browser runs

The C157 fallback styling is isolated by device ID and the rear model includes the two Stamp-P4X expansion sockets. Six sibling fallbacks match the base in computed styles and pixels. The Core P4X Touch guest accepted input and updated its display through both renderers.

[Report](report.md) · [Structured run](run.json) · [Browser evidence summary](evidence/browser-summary.json) · [Fallback regression differences](evidence/regression-summary.json)

Physical hardware, native Device Service and the full firmware matrix were outside this browser visual follow-up.

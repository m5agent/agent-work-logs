# PR #493 merge-conflict resolution

- Date 2026-12-23
- Result PASS for conflict resolution, platform contracts, Chromium and native virtual-device validation
- Work type branch integration
- Source [PR #493](https://github.com/m5agent/m5stack-esp-emulator/pull/493) and [issue #484](https://github.com/m5agent/m5stack-esp-emulator/issues/484)
- Revision [merge commit 76c15812](https://github.com/m5agent/m5stack-esp-emulator/commit/76c1581247bfb6f77d6423b2310a8b8a1cfed69e)
- Environment macOS arm64 with Python 3.12.14, Node 22.23.5, Chrome and isolated native esp32sim

The merge regenerated the project snapshot and refreshed the API inventory's OpenAPI fingerprint. The snapshot now lists 2,732 platform tests and the API inventory matches version 1.107.0.

The Chain Captain virtual-device replay observed 2, 1 and 1 ROM banners in the merged, UART0 and USB Serial/JTAG streams. The guest echoed `1+2`, returned `3` and produced three byte-identical API and ZIP captures. The Chromium HTTP fixture passed 36 checks. Physical hardware, browser-WASM firmware and the full guest matrix were NOT RUN.

- [Report and reproduction](report.md)
- [Structured run](run.json)
- [Chain Captain evidence summary](evidence/chain-captain.summary.json)
- [Chromium evidence summary](evidence/chromium.summary.json)

# PR 493 live serial capture and clipboard follow-up

- Date 2026-12-23
- Result PASS for the two serial regressions and the native Chain Captain replay
- Work type code change
- Source [PR #493](https://github.com/m5agent/m5stack-esp-emulator/pull/493) · [Issue #484](https://github.com/m5agent/m5stack-esp-emulator/issues/484)
- Revision [Platform commit 4291cb4d](https://github.com/m5agent/m5stack-esp-emulator/commit/4291cb4df443ff88387f175c32877f05e04335a2)
- Environment macOS arm64, isolated esp32sim Device Service and headless Chromium

When the log regrows beyond its old cursor, the workbench shows the new first line and Copy returns bytes from the new capture. A rejected binary clipboard write leaves the clipboard unchanged and shows the raw-download option. The native guest replay recovered 2/1/1 ROM banners across Merged, UART0 and USB Serial/JTAG and verified the live REPL and evidence ZIP.

- [Report and reproduction commands](report.md)
- [Structured run](run.json)
- [Chromium summary](evidence/chromium.summary.json)
- [Chain Captain virtual-device summary](evidence/chain-captain.summary.json)

Physical hardware, browser-WASM firmware and full guest matrices were NOT RUN.

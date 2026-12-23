# PR 493 growing serial capture restore

- Date 2026-12-23
- Result PASS for the Chromium regressions and native Chain Captain restore
- Work type code change
- Source [GitHub issue #484](https://github.com/m5agent/m5stack-esp-emulator/issues/484) and [PR #493](https://github.com/m5agent/m5stack-esp-emulator/pull/493)
- Revision [platform commit c1f7e16d](https://github.com/m5agent/m5stack-esp-emulator/commit/c1f7e16d0800cb42026c5c8fcf6e09a72080bab8)
- Environment macOS arm64, Python 3.12.14, Node 22.23.5, Chromium 156.0.8078.4, and isolated native esp32sim

The browser retained all 69,769 cached bytes in the pane and raw clipboard when the second page and its retry failed after a same-epoch restore. Completing the replay produced the exact 69,814-byte capture once. The native service delivered a byte-exact download after the transport fault was lifted.

- [Report and reproduction](report.md)
- [Structured run](run.json)
- [Chromium evidence summary](evidence/chromium.summary.json)
- [Chain Captain virtual-device evidence summary](evidence/chain-captain.summary.json)

Physical hardware, browser-WASM firmware, and the full runtime matrices were NOT RUN. The verified path used Chromium against the native Device Service.

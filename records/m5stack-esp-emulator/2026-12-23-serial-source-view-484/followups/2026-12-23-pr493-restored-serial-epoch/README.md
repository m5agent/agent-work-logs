# PR 493 serial capture after Device Service restart

- Date 2026-12-23
- Result PASS for terminal restoration, byte-exact Copy and Chain Captain regression
- Work type code change
- Source [PR #493](https://github.com/m5agent/m5stack-esp-emulator/pull/493) and [issue #484](https://github.com/m5agent/m5stack-esp-emulator/issues/484)
- Revision [platform commit 8cb75378](https://github.com/m5agent/m5stack-esp-emulator/commit/8cb7537879fe2b4d86a501a3276be038b28c3076)
- Environment macOS arm64, Python 3.12.14, Node 22.23.5, headless Chromium 156.0.8078.4 and native esp32sim

The baseline restored the new capture at epoch 0 and left the older bytes in both the terminal workbench and Copy. The fixed service restores epoch 3. The client rereads from byte zero both with the saved epoch and with legacy history that falls back to epoch 0.

- [Report and reproduction](report.md)
- [Structured run](run.json)
- [Restoration evidence](evidence/restoration.summary.json)
- [Chromium evidence](evidence/chromium.summary.json)
- [Native Chain Captain evidence](evidence/chain-captain.summary.json)

The Tab5 restoration replay used a persisted session fixture. The Chain Captain replay ran firmware in a virtual device. Physical hardware, a live Tab5 guest restart, browser-WASM firmware and full guest matrices were NOT RUN.

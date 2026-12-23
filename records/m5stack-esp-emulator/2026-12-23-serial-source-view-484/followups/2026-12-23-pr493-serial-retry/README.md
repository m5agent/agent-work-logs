# PR 493 workbench serial recovery after a failed read

- Date 2026-12-23
- Result PASS for workbench recovery, byte-exact Copy and Download, and native Chain Captain replay
- Work type code change
- Source [PR #493](https://github.com/m5agent/m5stack-esp-emulator/pull/493) and [issue #484](https://github.com/m5agent/m5stack-esp-emulator/issues/484)
- Revision [platform commit d80a4cfc](https://github.com/m5agent/m5stack-esp-emulator/commit/d80a4cfccc821bdf315ed4fd82660d49f40ad921)
- Environment macOS arm64, Python 3.12.14, Node 22.23.5, pinned Chromium 156.0.8078.4 and native esp32sim

The workbench retains the unchanged terminal serial view through an aborted byte-zero read. Chromium kept all 15 fixture bytes visible and copyable during the retry. In the workbench connected to an isolated Chain Captain Device Service, the same fault left all 705 guest console bytes visible and copyable through the restart. Both runs recovered and downloaded the original bytes.

- [Report and reproduction](report.md)
- [Structured run](run.json)
- [Chromium evidence](evidence/chromium.summary.json)
- [Chain Captain restart evidence](evidence/chain-captain-restart.summary.json)
- [Native Chain Captain serial evidence](evidence/chain-captain.summary.json)

Physical hardware, live Tab5 firmware, browser-WASM firmware and full guest matrices were NOT RUN.

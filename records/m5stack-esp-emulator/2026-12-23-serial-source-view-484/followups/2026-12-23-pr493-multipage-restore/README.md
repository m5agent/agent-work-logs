# PR 493 multipage serial restore

- Date 2026-12-23
- Result PASS for the exported workbench fixtures and native Chain Captain restart
- Work type code change
- Source [GitHub issue #484](https://github.com/m5agent/m5stack-esp-emulator/issues/484) and [PR #493](https://github.com/m5agent/m5stack-esp-emulator/pull/493)
- Revision [platform commit ac000d75](https://github.com/m5agent/m5stack-esp-emulator/commit/ac000d759cafac9b6c3c04927066f798b41a816c)
- Environment macOS arm64, Python 3.12.14, Node 22, Chromium 156.0.8078.4, and isolated native esp32sim

## Result

When the second page of a same-epoch restore and its retry failed, Chromium retained all 65,554 bytes in the pane and Copy. If the retry succeeded, the full capture appeared once. Download returned the entire capture after either case. A virtual Chain Captain restart replay also preserved all 69,769 bytes under the same fault.

## Files

- [Report](report.md)
- [Structured run](run.json)
- [Chromium evidence summary](evidence/chromium.summary.json)
- [Virtual Chain Captain evidence summary](evidence/chain-captain.summary.json)

Physical hardware, browser-WASM firmware and full guest matrices were NOT RUN. The replay used Chromium against a native Device Service.

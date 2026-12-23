# PR #493 serial source review fixes

- Date 2026-12-23
- Result PASS for the Chromium regressions and native Chain Captain replay
- Work type code change
- Source [PR #493](https://github.com/m5agent/m5stack-esp-emulator/pull/493)
- Revision [platform commit 07d4ebbd](https://github.com/m5agent/m5stack-esp-emulator/commit/07d4ebbd4bcb06844715bcb65c624ec5d5a4f480)
- Environment macOS arm64, Chromium workbench fixture and an isolated native esp32sim Device Service

Chromium recovered all 65,578 visible bytes, including raw `FF`, from the selected text, the selection clipboard and the Copy button clipboard. It downloaded the complete 135,081-byte USB Serial/JTAG capture while the workbench polling request was still held. An incomplete-response case displayed an error without creating a file. Share provided a manual link when the Clipboard API was absent.

The native Chain Captain replay verified the 2/1/1 banner counts, MicroPython prompt and character echo, wait and diagnostics routes, and byte-exact ZIP members. Physical hardware, browser-WASM firmware execution and the full guest matrix were NOT RUN.

- [Report and reproduction](report.md)
- [Structured run](run.json)
- [Chromium evidence summary](evidence/chromium.summary.json)
- [Native Chain Captain evidence summary](evidence/chain-captain.summary.json)

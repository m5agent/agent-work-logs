# ESP Emulator #484 serial source selection

- Date 2026-12-23
- Result PASS for the native guest serial path and workbench browser contracts
- Work type code change
- Source [GitHub issue #484](https://github.com/m5agent/m5stack-esp-emulator/issues/484)
- Revision [platform commit 8b1a6c44](https://github.com/m5agent/m5stack-esp-emulator/commit/8b1a6c4441297e3fb2901304ece5c6a5d3fbcb82)
- Environment macOS arm64, Python 3.12.14, isolated esp32sim Device Service and headless Chrome

## Results

On a virtual Chain Captain running stock MicroPython v1.26.1, the merged, UART0 and USB Serial/JTAG captures contained 2, 1 and 1 ROM banners respectively. Each serial API response matched its native evidence ZIP member byte for byte. The UART0 prompt appeared before input. Each character of `1+2` echoed before Enter, and the guest returned `3`.

The rendered workbench passed the browser selection, clipboard and download checks with an HTTP serial fixture. That fixture exercised repeated lines, source-specific output, CRLF and incremental echo.

## Files

- [Report](report.md)
- [Structured run](run.json)
- [Chain Captain evidence summary](evidence/chain-captain.summary.json)
- [Browser contract evidence summary](evidence/browser.summary.json)
- [Native reproduction script](code/verify_serial_sources.py)
- [PR #493 review fixes and validation](followups/2026-12-23-pr493-review-fixes/README.md)
- [PR #493 live capture and clipboard follow-up](followups/2026-12-23-pr493-live-epoch-and-clipboard/README.md)
- [PR #493 merge-conflict resolution](followups/2026-12-23-pr493-merge-main/README.md)
- [PR #493 Device Service restart follow-up](followups/2026-12-23-pr493-restored-serial-epoch/README.md)
- [PR #493 serial recovery after a failed read](followups/2026-12-23-pr493-serial-retry/README.md)
- [PR #493 multipage serial restore](followups/2026-12-23-pr493-multipage-restore/README.md)

- [PR #493 growing serial capture restore](followups/2026-12-23-pr493-growing-restore/README.md)

## Scope

Physical hardware, a browser-WASM guest, and full guest matrices were NOT RUN. The workbench browser run used an HTTP fixture. The firmware execution used the native Device Service.

# ESP Emulator serial restore cache documentation

- Date 2026-12-23
- Result PASS for documentation contracts and workbench host regressions
- Work type documentation correction
- Source [issue #484](https://github.com/m5agent/m5stack-esp-emulator/issues/484) and [merged PR #493](https://github.com/m5agent/m5stack-esp-emulator/pull/493)
- Revision `c627f529554ae7c3ade106a8f146e8f99d6fa568` on base `49a2cabd18f7f698743dfbe9a5fed0323739d828`
- Environment macOS arm64, Python 3.12.14, Node 22.23.5, Chrome 159.0.8154.113

The guide now describes how the workbench stages a same-epoch replay while keeping previous serial output visible and copyable. The generated snapshot reflects the new documentation line count.

The browser contract retained 69,769 visible and copyable bytes when the final replay page and its retry failed. A successful replay replaced the cache with the full 69,814 bytes. Prior [Chain Captain virtual-device validation](../2026-12-23-serial-source-view-484/followups/2026-12-23-pr493-growing-restore/report.md) exercised the shipped path on a native Device Service.

- [Report](report.md)
- [Structured run](run.json)
- [Check output summary](evidence/checks.summary.txt)

New native guest, browser-WASM guest, hardware, and full platform/runtime matrices were NOT RUN for this documentation correction.

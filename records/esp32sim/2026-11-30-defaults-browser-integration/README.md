# esp32sim default qualification and browser parity integration

- Date 2026-11-30
- Result PARTIAL, release gate blocked
- Work type code change and virtual-device validation
- Repository [m5agent/esp32sim](https://github.com/m5agent/esp32sim)
- Base `9c0447e8e38d0bafc2f124e6e8b8cc5994d30eee`
- Candidate `4cbb3e94091442386cea09aa2f1287725c1b995e`
- Environment macOS AArch64, Rust 1.100.0, native CLI virtual devices and Node.js WASM

Release workspace tests, both Clippy checks, the WASM build, the four instruction sentinels, and the CoreS3 and Cardputer-ADV suites passed. The cumulative gate is red at PaperMono IMU. The rebuilt firmware fails the same framebuffer check on the base and final candidate. The original image was unavailable.

- [Report](report.md)
- [Machine-readable record](run.json)
- [Gate and board verdicts](evidence/gate-summary.json)
- [Tab5 standalone receipt](evidence/tab5-standalone-receipt.json)
- [Staged Arduino firmware hash comparison](evidence/firmware-summary.json)

Physical hardware and browser UI execution were NOT RUN. Raw logs, firmware and frame captures remain in local scratch storage. The ordered merge commits identify the exact candidate source.

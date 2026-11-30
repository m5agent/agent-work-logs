# Browser Pages release with StopWatch on esp32sim

The standard hosted workflow published main merge `12ace97176f1fd3138a7dbcfa675f41d811ab4ca` with PRs #277, #303, #305, #306, #307, #308, and #309. [Production run](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46380197588) [Release tag](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261130-12ace971)

Live manifest SHA-256 `d17137ae744585c054668f498b4d0267f8f9ee64f90c7238ed6e9850fc43b62f`. Release archive SHA-256 `9050d8b5bd03f964a6e25274c3c47ac5ba26fc13794646604e15bf4e79901d3f`. All 2215 assets passed the same HTTPS size and SHA-256 checks. The source-built esp32sim runtime is `95c38ee42a52d3523b1e11aae1b9506383a16d39`, WASM SHA-256 `6231182b233dc5a560af56b5fe0364b5980ab0a1bb532d4e8a8cd2670ca16e3c`.

## Hosted gate

| Lane | PASS | FAIL | NOT RUN |
| --- | ---: | ---: | ---: |
| Required defaults | 45 | 0 | 0 |
| Frozen QEMU-WASM diagnostics | 45 | 2 | 0 |

- stickc-plus-se uiflow-buttons  recorded FAIL. Error: Guest button observation timed out: a released heartbeat

- cores3 fixed stock-reference recorded FAIL. Error: Guest pir condition timed out

## Live per-device evidence

These are Chrome virtual-device observations against this exact production manifest. The selector verifies browser admission and default. The guest column names actual checks on this export. [Machine-readable evidence](summary.json) [Previous release matrix](../2026-11-30-production-pages/report.md)

| Board | Admission | Default | Live evidence |
| --- | --- | --- | --- |
| nesso-n1 | esp32sim | esp32sim | PASS selector. PASS esp32sim board probe |
| nanoc6 | esp32sim | esp32sim | PASS selector. Guest NOT RUN on this export |
| atom-echo | Excluded | — | PASS selector. Guest NOT RUN on this export |
| atom-lite | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| atom-matrix | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS esp32sim board probe |
| atom-matrix-v11 | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS esp32sim board probe |
| atomu | Excluded | — | PASS selector. Guest NOT RUN on this export |
| basic-v27 | esp32sim | esp32sim | PASS selector. PASS esp32sim board probe |
| core2 | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS esp32sim board probe |
| m5stick | esp32sim | esp32sim | PASS selector. PASS esp32sim board probe |
| stickt2 | esp32sim | esp32sim | PASS selector. PASS esp32sim board probe |
| stickc | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| stickc-plus | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| stickc-plus-se | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| stickc-plus2 | esp32sim, qemu-wasm | qemu-wasm | PASS selector. PASS esp32sim board probe |
| tab5 | esp32sim | esp32sim | PASS selector. PASS esp32sim board probe / FAIL esp32sim original rev3 SDIO diagnostic / PASS esp32sim corrected rev3 SDIO diagnostic |
| atom-echos3r | esp32sim | esp32sim | PASS selector. PASS esp32sim board probe |
| atoms3 | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| atoms3-lite | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| atoms3r | esp32sim, qemu-wasm | qemu-wasm | PASS selector. PASS esp32sim board probe |
| atoms3r-cam | esp32sim | esp32sim | PASS selector. PASS esp32sim board probe |
| atoms3r-m12 | esp32sim | esp32sim | PASS selector. PASS esp32sim board probe |
| atoms3u | esp32sim | esp32sim | PASS selector. PASS esp32sim board probe |
| cardputer | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| cardputer-adv | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS qemu-wasm cross-site editor / PASS esp32sim cross-site editor |
| cores3 | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS qemu-wasm cross-site editor / PASS esp32sim cross-site editor |
| dial | esp32sim | esp32sim | PASS selector. Guest NOT RUN on this export |
| papercolor | esp32sim, qemu-wasm | qemu-wasm | PASS selector. PASS esp32sim board probe |
| paperdiy | esp32sim, qemu-wasm | qemu-wasm | PASS selector. Guest NOT RUN on this export |
| papermono | esp32sim, qemu-wasm | qemu-wasm | PASS selector. Guest NOT RUN on this export |
| papers3 | esp32sim, qemu-wasm | qemu-wasm | PASS selector. Guest NOT RUN on this export |
| stackchan | esp32sim, qemu-wasm | qemu-wasm | PASS selector. FAIL esp32sim continuous servo |
| stamplc | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS esp32sim board probe |
| sticks3 | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| stopwatch | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS esp32sim stock-v2.5.3 / PASS esp32sim stock-v2.5.5 / PASS esp32sim uiflow-editor / PASS esp32sim fixed touch |
| corematrix | qemu-wasm | qemu-wasm | PASS selector. Guest NOT RUN on this export |

Hardware validation was NOT RUN. The Tab5 rev 3 diagnostic isolates C6 transport. [Diagnostic correction and scope](../2026-11-30-tab5-rev3-reset/report.md)

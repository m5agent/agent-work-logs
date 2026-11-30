# Tab5 rev 3 ESP-Hosted reset regression

The Tab5 ESP-IDF station fixture reproduced a C6 reset hold on the reviewed rev 3 SDIO wiring. ESP-Hosted 2.0.13 reset logic asserted GPIO15 after releasing the active-low line. The [fork change](https://github.com/m5agent/esp32sim/tree/dd9cb7221ca9d34296f30f0c0e1bd364679c0941/tools/tab5) removes that final assertion from the diagnostic firmware and adds a clean build with versioned dependency pins and baseline and corrected virtual-device tests.

| Firmware | CMD5 | C6 | P4 resets | Regression |
| --- | --- | --- | ---: | --- |
| Baseline | No OCR response | Held in reset | 3 | PASS |
| Corrected | OCR `0xa0ff8000` | Init and RPC `0x116 → 0x216` | 0 | PASS |

Native esp32sim-p4 SHA-256 `5fdb8a74863293fa0e9bedb25b7851e74a2e06830d84dafc3f56ff5a3843ff88`. Baseline firmware SHA-256 `1301b6c4864b632d837a24c7d04b7d0f7ba7c87c9f311ad1b8988424be252af0`. Corrected firmware SHA-256 `dd8fe54f68d67cf4a484f408f46fd232df6cfd89e1778dbbf283d3e13707e933`. Both runs use the same P4 rev 3 and C6 ROMs, same ESP-Hosted 2.0.13 C6 archive and same wiring and assert that the guest exits within the bounded runner. [Hashes and checks](summary.json)

Use the branch README to build both unmodified and patched fixture images and run the positive and negative regression. The preceding [Chrome transport validation](../2026-11-30-tab5-rev3-reset/report.md) uses independently captured browser bytes. The test here covers transport. Stock rev 3 launcher and touch, and physical hardware validation, are NOT RUN.

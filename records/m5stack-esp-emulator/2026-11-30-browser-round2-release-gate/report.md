# Pages round 2 browser gate checkpoint

Browser-WASM virtual-device validation. The prior serial gate recorded 52 PASS, one CoreS3 QEMU-WASM wall-clock FAIL and 19 NOT RUN. Each unrun row identified fail-fast dispatch as its cause. [Prior gate evidence](https://github.com/m5agent/agent-work-logs/tree/8307b93b12332e43bbf5aaca9eaf9f78c4d3a04a/records/m5stack-esp-emulator/2026-11-27-esp32sim-browser-round2/followups/2026-11-28-publication-gate-blockers)

The revised scheduler ran all 19 previously skipped QEMU-WASM cases. Eighteen passed. AtomS3 Lite recorded a guest panic in its QEMU-WASM diagnostic and its esp32sim input probe passed. A separate mixed-subset result failed because its 10 esp32sim receipts predated a runner-source edit. The gate rejected those receipts and continued the QEMU-WASM cases.

The full mixed plan retains 72 QEMU-WASM cases and adds 16 esp32sim receipts. It requires 44 cases and records 44 diagnostics. A board whose default is QEMU-WASM retains required editor, input and fixed examples. The release policy follows the project's esp32sim migration and the QEMU backend freeze. [Gate source](https://github.com/m5agent/m5stack-esp-emulator/compare/3ec64361ca9094fff773f32614e5ed13e8fe54a2...485e63a47db76b192bfedf44c6d3eb8657351541)

The paired test used the same firmware on both engines. Cardputer K132, StickS3 and Core2 matched frames and responded earlier on esp32sim. StopWatch, StackChan, PaperDIY, PaperMono, PaperS3 and StickC Plus2 showed frame differences. PaperColor matched frames and responded earlier on QEMU-WASM. The separate Core2 memory fixture read 8 MiB and verified HIMEM pages 127, 128 and 255.

Eight cross-origin cases and thirteen default-board cases passed on the preliminary integrated fork. Two rebuilt camera fixtures passed AtomS3R-CAM and M12 guest capture and browser preview checks. M5Stick OLED and StickT2 encoder diagnostic fixtures passed.

- Tab5 rev 0 reproduced the stock launcher and ADC selection after a readiness fix. The C6 sidecar reported ESP-Hosted 2.0.13 and returned RPC 0x216 for 0x116. A rev-3 build with Tab5 SDIO pins set to CLK 12, CMD 13, D0–D3 11/10/9/8 and reset 15 booted and initialized the C6 slave interface. Host initialization remained pending at guest 84.04 s. [Tab5 pin map](https://docs.m5stack.com/en/core/Tab5)
- StackChan reached seven commanded servo positions before a read failure. A repeat reached two positions before Y write failure.
- AtomU and classic Atom Echo stalled at 0.50 s and 0.52 s in the browser, including the interpreter controls. Worker cleanup was observed.

The final fork milestone points to 4cbb3e94091442386cea09aa2f1287725c1b995e. Its source-built WASM SHA-256 is d0e7b461c929e0b8cbbef9e16d882672371aa3695aa6ff7c6d533ea6a4883b42. The full gate and release are in progress. The existing HTTPS site serves pages-20261127-dd6265db, with manifest SHA-256 38cf12dcfdb8d9cdc3ecab92d7fa3cc568cf75a652a9048033031d738cadf1dd. [Fork milestone](https://github.com/m5agent/esp32sim/tree/4cbb3e94091442386cea09aa2f1287725c1b995e) · [Existing Pages release](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261127-dd6265db)

## Browser catalog

Admission and default describe the project source. The local column reports the provisional evidence in this record. Live checks on the new release are pending for every device.

| Device | Admission | Default | Local guest result |
| --- | --- | --- | --- |
| atom-echo | Excluded | Unavailable | esp32sim guest FAIL |
| atom-echos3r | esp32sim | esp32sim | esp32sim guest PASS |
| atom-lite | esp32sim | esp32sim | esp32sim guest PASS / QEMU-WASM PASS |
| atom-matrix | esp32sim | esp32sim | esp32sim guest PASS |
| atom-matrix-v11 | esp32sim | esp32sim | esp32sim guest PASS / QEMU-WASM PASS |
| atoms3 | esp32sim | esp32sim | esp32sim guest PASS / QEMU-WASM PASS |
| atoms3-lite | esp32sim | esp32sim | esp32sim guest PASS / QEMU-WASM FAIL |
| atoms3r | esp32sim | QEMU-WASM | QEMU-WASM PASS |
| atoms3r-cam | esp32sim | esp32sim | esp32sim guest PASS |
| atoms3r-m12 | esp32sim | esp32sim | esp32sim guest PASS |
| atoms3u | esp32sim | esp32sim | esp32sim guest PASS |
| atomu | Excluded | Unavailable | esp32sim guest FAIL |
| basic-v27 | esp32sim | esp32sim | esp32sim guest PASS |
| cardputer | esp32sim | esp32sim | esp32sim guest PASS / QEMU-WASM PASS |
| cardputer-adv | esp32sim | esp32sim | esp32sim guest PASS |
| core2 | esp32sim | esp32sim | esp32sim guest PASS / QEMU-WASM PASS |
| corematrix | QEMU-WASM | QEMU-WASM | QEMU-WASM PASS |
| cores3 | esp32sim | esp32sim | esp32sim guest PASS |
| dial | esp32sim | esp32sim | NOT RUN in this checkpoint |
| m5stick | esp32sim | esp32sim | esp32sim guest PASS |
| nanoc6 | esp32sim | esp32sim | NOT RUN in this checkpoint |
| nesso-n1 | esp32sim | esp32sim | esp32sim guest PASS |
| papercolor | esp32sim | QEMU-WASM | QEMU-WASM PASS |
| paperdiy | esp32sim | QEMU-WASM | QEMU-WASM PASS |
| papermono | esp32sim | QEMU-WASM | QEMU-WASM PASS |
| papers3 | esp32sim | QEMU-WASM | QEMU-WASM PASS |
| stackchan | esp32sim | QEMU-WASM | QEMU-WASM PASS |
| stamplc | esp32sim | esp32sim | esp32sim guest PASS / QEMU-WASM PASS |
| stickc | esp32sim | esp32sim | esp32sim guest PASS / QEMU-WASM PASS |
| stickc-plus | esp32sim | esp32sim | esp32sim guest PASS |
| stickc-plus-se | esp32sim | esp32sim | esp32sim guest PASS / QEMU-WASM PASS |
| stickc-plus2 | esp32sim | QEMU-WASM | QEMU-WASM PASS |
| sticks3 | esp32sim | esp32sim | esp32sim guest PASS / QEMU-WASM PASS |
| stickt2 | esp32sim | esp32sim | esp32sim guest PASS |
| stopwatch | esp32sim | QEMU-WASM | QEMU-WASM PASS |
| tab5 | esp32sim | esp32sim | esp32sim guest PASS |

## Reproduction

Build the pinned esp32sim and the mixed site. Run the cross-origin and board runners in platform/tests and supply their matching evidence files to test_public_qemu_admitted_boards.mjs. Use a one-worker run and preserve every diagnostic receipt. [Hosted preview](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46337195429)

Hardware validation and the final Pages release are pending.

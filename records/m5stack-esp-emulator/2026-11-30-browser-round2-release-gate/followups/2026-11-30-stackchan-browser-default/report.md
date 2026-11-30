# StackChan esp32sim browser default comparison

The mixed Pages candidate was rebuilt from fork `7993285e7b82884b1d3f1bc75da2ff2962bc743f` with the reviewed Rust and WASM settings. WASM SHA-256 `c7281502fcdd6bc34e14f05d2459da1f9d9b4c215b3a48a125dc0448377a22eb`. Candidate export manifest SHA-256 `b3f36389054b868b4f545770a1e34e6a86d60f378c6c224e4e79477916176e72`. The uploaded board firmware stays outside the static export. [Fork's motion regression](https://github.com/m5agent/agent-work-logs/blob/8affe5ce0a5948f7b906694ebe3b1bd655055bb4/records/m5stack-esp-emulator/2026-11-30-stackchan-servo-framing/report.md)

| StackChan guest path | esp32sim | Frozen QEMU-WASM |
| --- | --- | --- |
| 320 × 240 fixed display and guest touch | PASS | PASS |
| Eight servo commands and matching dual-axis UART readbacks | PASS | PASS in the extended fixed-fixture replay |
| UIFlow editor and same-firmware guest execution | PASS including Unicode, errors, imported Python, red framebuffer, Run, Interrupt and rerun | PASS |
| Original PMIC driver using keyboard and pointer | PASS with release heartbeats | PASS |
| Original Si12T driver's three body-touch zones | PASS for all six keyboard/pointer press and release pairs | PASS |

Both lanes ran the pinned `407f6260400da1b0d10d2374917c7eabd43e6b3bed614afcb97a8d09a7f4af18` fixed fixture and the `8ed58bd2c21ccb811fcef5ffbce902ebe3a8eea7cb005d641a4c3ecf54df0394` composed editor fixture. The targeted aggregate recorded five required esp32sim PASS and four QEMU-WASM diagnostic PASS. Each path tore down its observed Workers. The normal QEMU fixed gate captured two pose commands before stopping. The separate extended comparison held the same QEMU guest until all eight command and readback pairs matched, then verified normal Worker teardown. The first esp32sim editor harness expected the programming image to be automatically selected, but the default engine offers the fixed probe on board selection. Explicitly selecting the programming firmware through the existing public UI corrected the harness and all three workbench cases passed. [Exact test, guest and runtime receipts](summary.json)

The same preflight passed both stock Tab5 rev 0 GT911 images using the C6 archive and verified Worker loads, and the two CoreS3 Unit and three ADV CAP radio guest paths. Stock rev 3 launcher and touch remain NOT RUN because both stock images select rev 0. Results here are Chrome virtual-device validation. Physical hardware is NOT RUN. The full hosted publication gate is separate from this nine-case comparison.

Source `5ec86e9fc69f6939bd0c319aa9324a60932ae889`. Run the board guest runner with `stackchan stackchan-servo` and the StackChan esp32sim workbench runner against the candidate URL, then pass those receipts to the targeted aggregate with `M5_QEMU_GATE_DEVICES=stackchan`. Both test suites use the existing browser selector and guest programs.

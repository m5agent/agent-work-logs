# FastEPD milestone full gate

The checkout resolved `m5-milestone-fastepd-clippy-20261202` to exact fork `a62c8769c144a402da672682bc4400e95988332b`. Each stage started after one-minute host load fell below 8. The original firmware and stock controls ran through the stated virtual device or CLI board model. The fork base for the comparison was `d1c930adffaa8d94d03856eb0276df17da668002`.

| Check | Result |
|---|---|
| Release workspace | PASS, 2153 passed, 0 failed |
| Native strict Clippy | PASS |
| WASM strict Clippy | PASS |
| Four instruction sentinels | PASS |
| CoreS3 | 15/15 |
| Cardputer ADV | 11/11 |
| Tab5 | 25 PASS, 1 DOCS-DEFECT, 2 NOT RUN |
| PaperS3 docs and stock | 10 PASS |
| PaperDIY docs and stock | 7 PASS |
| PaperMono e-paper batch | 23 PASS, 1 FAIL, 1 DOCS-DEFECT, 2 NOT RUN |
| PaperColor e-paper batch | 15 PASS, 2 DOCS-DEFECT |
| StickC Plus2 docs and stock | 11 PASS, 1 DOCS-DEFECT |
| ET047TC1 panel and Paper board tests | PASS / PASS |
| Exact DeskFolio | PASS |

The parent fork `aafa4dfa7da9e36e9deacdbf2683b47d7d4588c9` passed release workspace and exact DeskFolio, and failed both strict Clippy lanes. Native flagged the ET047TC1 pass cadence and its test oracle. WASM flagged the cadence alone. The tagged fix-forward kept the same behavior while clearing both strict lanes. The coordinator directed the remaining serial gate to the tagged child. [Fix-forward gate](https://github.com/m5agent/agent-work-logs/blob/d7c8802c66a3634676a96783401a553a549f134a/records/esp32sim/2026-12-02-fastepd-clippy-fix-forward/report.md)

The exact DeskFolio 4.3.0 image rendered the language chooser and advanced to Wi-Fi setup on the specified touch, as in the QEMU control. The frames differ in quantization and device state. The [original exact-image report](https://github.com/m5agent/agent-work-logs/blob/b8e42846c0b6a66c3e5fe82687ac4f2df5af4d90/records/m5stack-esp-emulator/2026-12-01-issue-351-papers3-fastepd/report.md) documents the white baseline. The receipt retains original-image hashes and panel evidence.

The e-paper table retains the named verdicts and baseline controls. Any rows marked NOT RUN did not have the pinned merged input image available. PaperMono `microsd` used a reconstructed `PaperMonoTest.jpg`. The SDMMC reads and rendered bands were observed, and the parent and tagged output PNGs were byte-identical. The original seven-band oracle still fails with the reconstructed fixture. This is pre-existing and outside the lint change. The four instruction sentinels use paired firmware, immutable ROM hashes and the original measurement in native release mode. Physical hardware was NOT RUN.

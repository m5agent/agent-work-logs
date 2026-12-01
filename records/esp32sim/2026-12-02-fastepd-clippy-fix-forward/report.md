# FastEPD Clippy fix-forward

Fork branch `m5/fix-fastepd-clippy` is `a62c8769c144a402da672682bc4400e95988332b`, based directly on `aafa4dfa7da9e36e9deacdbf2683b47d7d4588c9`. The production change uses the integer divisibility predicate for the same eight-pass cadence. The remaining edits keep the FastEPD fixtures lint-clean while preserving their pass indices, fixed chunk sizes, and test inputs. Stable Rust 1.100.1 is the compiler used for both lanes.

| Check | Exact branch result |
|---|---|
| Native and WASM strict Clippy | PASS / PASS |
| Release workspace | 2153 passed, 0 failed |
| PaperS3 docs and stock | 10 PASS |
| PaperDIY docs and stock | 7 PASS |
| PaperMono e-paper batch | 23 PASS, 1 FAIL, 1 DOCS-DEFECT, 2 NOT RUN |
| PaperColor e-paper batch | 15 PASS, 2 DOCS-DEFECT |
| ET047TC1 panel and Paper board tests | PASS / PASS |
| Exact DeskFolio 4.3.0 | PASS |

DeskFolio reached the language chooser, accepted the original touch and rendered Wi-Fi setup. Both RGB frames were byte-identical to the corresponding frames on the parent commit. The exact input hash, frame evidence digest and per-case e-paper receipts are recorded. The PaperMono LoRa rows require pinned merged images absent from the archive. The reconstructed PaperMono SD fixture reached the SDMMC read and display path. The original seven-band oracle measured the same differing values on this commit and its parent. The canonical JPEG fixture was unavailable. The target and radio stack are outside the lint change. This was virtual-device validation. Physical hardware was NOT RUN.

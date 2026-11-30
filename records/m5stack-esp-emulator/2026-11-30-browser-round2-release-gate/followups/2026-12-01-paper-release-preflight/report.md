# Final Paper and browser fixture release preflight

Virtual-device validation on the complete local mixed export from main
`9d90b90e3cdc3ba00b9e020e5607a2dd4c7a89c3`. The source-built browser WASM
uses fork `b4f231005cf48d8d3d539929f711ff04c3bb4c8b`, digest
`300bff3079358e01015cbec5233c710b178eeb9c4367b0843bc25ffd689d9227`. Its
2,222-asset local manifest hashes to
`0784637e935d52e16d60dc1f314fec11ce0be13f338e9ff0ee0a3e7416369889`.
[Exact gate and microphone receipts](summary.json).

| Case class | PASS | FAIL | NOT RUN |
| --- | ---: | ---: | ---: |
| Required | 51 | 0 | 0 |
| Frozen QEMU-WASM diagnostics | 61 | 2 | 0 |

All 114 cases ran. Two QEMU-WASM PaperDIY cases recorded guest panics during
UIFlow editor and input-observer boot. Required PaperDIY cases passed on its
esp32sim default. Before the aggregate, the unchanged export passed embedded
guest checks, fixed board probes, StopWatch stock, all StackChan workbench
checks, all Paper workbench checks, Canvas controls, and the original
CoreMatrix firmware. The additional same-export checks passed both CoreS3
Units and the three Cardputer-ADV radio pairs.

PaperColor replayed the original recorder from firmware SHA-256
`29a99397fe8d0a490699a281835dc378260d90d3efe1f6c1447e84197164a563`. Both
700 Hz and 1,200 Hz WAV inputs passed 19 of 19 sampled output windows. The
silence control measured zero RMS. Each live emulator Worker exited during
the local browser teardown. These checks cover the modeled digital signal.

[Production run 46476741325](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46476741325)
continues its separate hosted gate. Hardware validation is NOT RUN.

## Expanded board and memory recheck

Fourteen additional admitted probes passed on the local export, including the
headless boards and camera fixtures. Tab5 and PaperColor passed in the main
staging lanes. Core2 independently read back data across HIMEM pages 127, 128
and 255 with 8 MiB physical PSRAM. StickC Plus2’s fixed probe passed with the
2 MiB Worker configuration. Its separate exact allocation-test image was
unavailable, so that guest test is NOT RUN on this fork.

# PR #83 PIE CFG readback correction

The independent virtual-device review replayed the guest instruction sequences from both signed and unsigned saturation regressions at `0a61b20b9d4ae88abcbb12259fb300c12b118e75`. Each probe wrote CFG with `0x100` and SAR with `1`, shifted `0x80000000` to trigger saturation, shifted an in-range lane of `1`, then read CFG twice. [Regression source](https://github.com/m5agent/esp32sim/blob/0a61b20b9d4ae88abcbb12259fb300c12b118e75/riscv-rv32/tests/semantics.rs#L983)

| ESP32-P4 virtual runtime | First CFG read | Second CFG read | `vxsat_en` (bit 8) |
| --- | --- | --- | --- |
| esp-emu v1.6.0, P4 rev 3.1 | `0x004` | `0x000` | Clear in both reads |
| esp32sim, JIT and interpreter | `0x104` | `0x100` | Set in both reads |

For both shift forms, `vxsat` (bit 2) survived the in-range shift and cleared on the first read. The prior PR text attributed the esp32sim CFG values to esp-emu. The device docs and regression comment now identify each runtime's readback. The fork's assertions still check the full CFG values under TRM Register 4.1. [Correction commit](https://github.com/m5agent/esp32sim/commit/48d1d709db80cce0d03233d4ef87995373524124)

- **PASS** · `CARGO_BUILD_JOBS=2 cargo +stable test -p riscv-rv32 --locked` at the correction commit, with 114 passed, zero failed and two external objdump tests ignored. `git diff --check` passed. The Rust diff contains documentation comments only.
- **PASS** · The reviewer verified saturating-form SAR readback 31, 32 and 63. Shift 32 acted as zero and 63 matched 31. The vendor trapped on the truncating forms. The fork's truncating-form results come from its guest tests and the TRM.
- **NOT RUN** · Repeat CLI replays at the correction commit, full workspace CI and physical hardware. The CLI results above come from the independent reviewer’s retained serial evidence.

The replay summary retains instruction words, Flash hashes, readbacks, and completion markers. Host and networking diagnostics are omitted from this derived summary. Run metadata records the package check separately from the earlier emulator replay.

- [Replay evidence summary](evidence/pr83-cfg-replay-summary.json)
- [Follow-up run metadata](run-pr83-cfg.json)

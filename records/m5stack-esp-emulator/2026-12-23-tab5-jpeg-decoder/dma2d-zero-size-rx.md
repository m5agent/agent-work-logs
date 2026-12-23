# DMA2D rejects zero-size 1D RX descriptors

[PR #78](https://github.com/m5agent/esp32sim/pull/78) · [Issue #490](https://github.com/m5agent/m5stack-esp-emulator/issues/490)

Baseline `16205983613eb98cb1f601ae0d1014704ec6a369`. Fix [`a41dcb6a`](https://github.com/m5agent/esp32sim/commit/a41dcb6a16182b139a4914a05aeaacf6bbe5bd53).

The 1D RX scatter path now rejects zero buffer capacity before writing memory or following the next link. The RX channel parks at the offending descriptor and raises IN_DSCR_ERR. The descriptor keeps its owner bit and the next descriptor stays untouched. Section 6.4.9 requires a nonzero 1D SIZE. Table 6.4-1 defines RX LENGTH as hardware writeback. Existing RX descriptors with initial LENGTH=0 remain valid when SIZE is nonzero. [ESP32-P4 rev 1.3 TRM §6.4.9](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf#page=391) · [Table 6.4-1](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf#page=381)

## Virtual-device validation

The ESP32-P4 rev 1.0 SocBus fixture writes bytes `44 33 22 11` through DMA2D M2M using a marked four-byte TX descriptor. In the first test, TX then encounters a CPU-owned descriptor with owner checking enabled. In the second test, TX terminates normally and the zero-size RX descriptor links to a valid four-byte RX successor. The fixture checks every word of both RX descriptors, both buffer words, RX PARK, current descriptor address, EOF address and the RX interrupt source.

| Revision | TX input | Result | TX raw | RX raw | Invalid RX DW0 | Successor DW0 | Successor buffer |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `16205983` | Four bytes, then owner fault | **FAIL** | `0x7` | `0x401` | `0x0` | `0x80000004` (unlinked) | `0xfeedface` |
| `16205983` | Valid terminal TX, linked RX successor | **FAIL** | `0xb` | `0x3` | `0x0` | `0x40010004` | `0x11223344` |
| `a41dcb6a` | Four bytes, then owner fault | **PASS** | `0x7` | `0x8` | `0x80000000` | `0x80000004` (unlinked) | `0xfeedface` |
| `a41dcb6a` | Valid terminal TX, linked RX successor | **PASS** | `0xb` | `0x8` | `0x80000000` | `0x80000004` | `0xfeedface` |

Both fixed cases asserted the RX descriptor error interrupt and kept the invalid descriptor's destination word at `0xdeadbeef`. RX DONE, successful EOF and descriptor empty stayed clear. The prior six-byte exact-fill and seven-byte partial-fill tests passed.

## Reproduction and checks

Use stable Rust 1.100.1 with `CARGO_BUILD_JOBS=2`, `RUST_TEST_THREADS=2` and `CARGO_PROFILE_RELEASE_LTO=off`. Apply just the test changes from the fix to the baseline to reproduce both failures under `cargo test --locked --release -p esp32p4 --lib dma2d_zero_size_rx`. Run the same command on the fix to reproduce both passes. The fixture programs modeled registers and RAM and uses no external firmware image.

- `cargo test --locked --release -p esp32p4 --lib dma2d` · **PASS**, 8 passed.
- `cargo test --locked --release -p esp32p4 --test jpeg` · **PASS**, 9 passed.
- `cargo test --locked --release -p esp-periph --lib dma2d` · **PASS**, 10 passed.
- `cargo test --locked --release -p esp-periph --lib i2c` · **PASS**, 8 passed.
- `cargo test --locked --release -p esp32s31 --lib dma2d` · **PASS**, 1 passed.
- `cargo clippy --locked --workspace --all-targets -- -D warnings` · **PASS**. Cargo retained the existing WASM manifest warning.
- `cargo clippy --locked --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings` · **PASS**.
- `tools/fetch-rom-elfs.sh "$CI_ROMS"` and `ESP32SIM_ROM_DIR="$CI_ROMS" cargo test --locked --release --workspace -- --include-ignored --skip external_` · **PASS**, 2,392 passed, including all 48 CLI goldens.
- Diff, PR scope and evidence privacy checks · **PASS**.

**NOT RUN.** Tab5 application replay, physical hardware, production browser WASM runtime and the host platform suite. The P4 MMIO tests exercise the invalid descriptor path directly. The [earlier Tab5 replay](dma2d-rereview.md) remains evidence for its recorded head.

[Structured evidence](evidence/dma2d-zero-size-rx-summary.json)

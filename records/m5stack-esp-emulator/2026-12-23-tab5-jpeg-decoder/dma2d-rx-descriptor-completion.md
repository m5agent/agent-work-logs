# DMA2D RX descriptor completion on a TX fault

[PR #78](https://github.com/m5agent/esp32sim/pull/78) · [Issue #490](https://github.com/m5agent/m5stack-esp-emulator/issues/490)

Baseline `241bb4303fc5bc092f3e531b04f5d3724abffb7f`. Fix [`16205983`](https://github.com/m5agent/esp32sim/commit/16205983613eb98cb1f601ae0d1014704ec6a369).

## Virtual-device validation

The ESP32-P4 rev 1.0 regression writes an eight-byte TX prefix through the DMA2D MMIO path with RGB888 identity conversion and TX CHECK_OWNER enabled. A CPU-owned successor faults. Both RX sizes receive the six bytes of two complete pixels, producing destination words `0x11223344` and `0xdead7788`. The upper two bytes of the second word retain their original value. The RX fixture seeds the upper LENGTH field in DW1 to observe its writeback.

| Revision | RX SIZE | Result | TX RAW | RX RAW | RX DW0 | RX DW1 |
| --- | ---: | --- | --- | --- | --- | --- |
| `241bb430` | 6 | **FAIL** | `0x7` | `0x0` | `0x80000006` | `0x40004000` |
| `16205983` | 6 | **PASS** | `0x7` | `0x1` | `0x00018006` | `0x40000000` |
| `16205983` | 7 | **PASS** | `0x7` | `0x0` | `0x80000007` | `0x40004000` |

The six-byte descriptor returns ownership, reports LENGTH=6 and asserts IN_DONE through the P4 interrupt matrix. The seven-byte control retains DMA ownership with IN_DONE clear. Both park RX without setting SUC_EOF or updating the successful EOF descriptor address. The four-byte exact-fill test also now asserts the RX interrupt when TX faults after four usable bytes.

The old scatter loop equated exhausting the available bytes with an unfinished RX descriptor. When the descriptor fills, the fix writes it back and raises IN_DONE. A successful end of frame adds SUC_EOF. Table 6.4-1 specifies the RX owner and LENGTH writeback fields. Section 6.6 defines descriptor completion and successful image EOF as separate events. [Descriptor fields](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf#page=381) · [Interrupts](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf#page=394)

The supplied reviewer probe passed all four tests against the fixed release library. Its matrix matched all 80 MMIO combinations, including 60 TX fault cases and 20 normal transfers.

## Reproduction and checks

Use stable Rust 1.100.1 with `CARGO_BUILD_JOBS=2`, `RUST_TEST_THREADS=2` and `CARGO_PROFILE_RELEASE_LTO=off`. For the workspace suite, fetch the pinned ROM fixtures with `tools/fetch-rom-elfs.sh "$CI_ROMS"`. The focused binary SHA-256 is `83789b86f0f058a259f17e6e324a1b8eb49b16d0a176e0367efe32fb898f4777`. The fixture supplies registers and memory through SocBus and uses no firmware image.

To reproduce the historical **FAIL**, apply the new regression function to `241bb4303fc5bc092f3e531b04f5d3724abffb7f` and run `cargo test --locked --release -p esp32p4 --lib dma2d_m2m_retires_full_rx_descriptor_without_eof_on_tx_fault`. The baseline assertion read `(0, 0x80000006, 0x40004000)` for RX raw, DW0 and DW1. Run the same test on the fixed commit for the **PASS** cases.

- `cargo test --locked --release -p esp32p4 --lib dma2d` — **PASS**, 6 passed and 0 failed.
- `cargo test --locked --release -p esp32p4 --test jpeg` — **PASS**, 9 passed and 0 failed.
- `cargo test --locked --release -p esp-periph dma2d` — **PASS**, 10 passed and 0 failed.
- `cargo test --locked --release -p esp-periph i2c` — **PASS**, 8 passed and 0 failed.
- `cargo test --locked --release -p esp32s31 --lib dma2d` — **PASS**, 1 passed and 0 failed.
- `ESP32SIM_ROM_DIR="$CI_ROMS" cargo test --locked --release --workspace -- --include-ignored --skip external_` — **PASS**, 2,390 passed and 0 failed.
- `cargo clippy --locked --workspace --all-targets -- -D warnings` — **PASS**.
- `cargo clippy --locked --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings` — **PASS**.
- `node tools/check-evidence-privacy.mjs` — **PASS**.
- `git diff --check HEAD^ HEAD; git diff --check <PR-base>...HEAD` — **PASS**.
- `check_pr_scope.py --base ee5179a690272eb9a785bd732a64aa4a861a5f42 --head HEAD` — **PASS**.

Native Clippy also printed the existing Cargo manifest warning for the WASM JIT dependency. The workspace result includes all 48 CLI goldens. The archived log receipts omit local paths and process details.

**NOT RUN.** Tab5 application replay, physical hardware, production WASM runtime and host platform tests. The MMIO test exercises the exact descriptor fault path. The earlier [Tab5 application replay](dma2d-rereview.md) remains prior-head evidence.

[Structured evidence](evidence/dma2d-rx-descriptor-completion-summary.json)

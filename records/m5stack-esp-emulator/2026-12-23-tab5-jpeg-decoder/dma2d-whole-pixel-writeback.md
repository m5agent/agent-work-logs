# DMA2D whole-pixel writeback on TX descriptor fault

Baseline `edec1bcdfefd2c1b6d504a61868112931b49ba78`. Fixed head [241bb430](https://github.com/m5agent/esp32sim/commit/241bb4303fc5bc092f3e531b04f5d3724abffb7f). [PR #78](https://github.com/m5agent/esp32sim/pull/78)

## Virtual-device validation

The ESP32-P4 rev 1.0 MMIO fixture enabled TX AUTO_WRBACK and CHECK_OWNER and started two DMA-owned TX descriptors followed by a CPU-owned successor. The first TX descriptor was EOF-marked. RX used one DMA-owned 16-byte M2M descriptor over a buffer initialized to `0xdeadbeef` words.

| Execution | TX raw | RX raw | Destination words 0–2 |
| --- | --- | --- | --- |
| RGB888, baseline with owner checking | `0x7` | `0x8` | `0xdeadbeef`, `0xdeadbeef`, `0xdeadbeef` |
| RGB888, fixed with owner checking | `0x7` | `0x0` | `0x11223344`, `0xdead7788`, `0xdeadbeef` |
| 16-bit byte swap, fixed with owner checking | `0x7` | `0x0` | `0x22114433`, `0xdead8877`, `0xdeadbeef` |

The RGB888 prefix contains eight bytes. The model writes two pixels and discards the remaining two bytes. The 16-bit prefix contains seven bytes. The model swaps and writes three complete pixels and discards the remaining byte. RX DW0 stays `0x80000010` in both runs. TX returns both completed descriptors to the CPU and latches the first descriptor for EOF. With TX owner checking disabled, each chain copies all 12 bytes, with TX raw `0xb`, RX raw `0x3`, and RX DW0 `0x40030010`.

TRM §6.4.7 defines 16-bit and 24-bit pixel processing. §6.4.9 assigns descriptor faults to the direction whose descriptor failed, and §6.4.10 defines descriptor EOF and terminal EOF. The model uses those semantics to decide which whole pixels from the transferred prefix reach memory. The fixture uses internal SRAM, where §6.4.11 permits unaligned payloads. [ESP32-P4 rev 1.3 TRM](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf#page=387)

## Checks

Rust stable 1.100.1 on macOS ARM64 with `CARGO_BUILD_JOBS=2`, `RUST_TEST_THREADS=2` and `CARGO_PROFILE_RELEASE_LTO=off`. The fixture uses synthetic descriptors. Focused test binary SHA-256 `5762a0eb58b4899573af1d20620053c67c3d6554638d1e7d5d2179953dad5306`.

- `cargo test --locked --release -p esp32p4 --lib dma2d` — **PASS**, 5 passed and 0 failed.
- `cargo test --locked --release -p esp32p4 --test jpeg` — **PASS**, 9 passed and 0 failed.
- `cargo test --locked --release -p esp-periph --lib dma2d` — **PASS**, 10 passed and 0 failed.
- `cargo test --locked --release -p esp-periph --lib i2c` — **PASS**, 8 passed and 0 failed.
- `cargo test --locked --release -p esp32s31 --lib dma2d` — **PASS**, 1 passed and 0 failed.
- `ESP32SIM_ROM_DIR="$CI_ROMS" cargo test --locked --release --workspace -- --include-ignored --skip external_` — **PASS**, 2,389 passed and 0 failed, including all 48 CLI goldens.
- `cargo clippy --locked --workspace --all-targets -- -D warnings` — **PASS**.
- `cargo clippy --locked --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings` — **PASS**.
- `node tools/check-evidence-privacy.mjs` — **PASS**.
- `git diff --check` across the worktree, follow-up commit and PR range — **PASS**.

**NOT RUN on this head.** Tab5 firmware replay, physical hardware, production WASM runtime smoke and host platform tests. The [earlier Tab5 replay](dma2d-rereview.md) completed 16 JPEG decodes with zero JPEG timeouts and still rebooted after eight I2C0 store faults.

[Structured regression evidence](evidence/dma2d-whole-pixel-writeback-summary.json)

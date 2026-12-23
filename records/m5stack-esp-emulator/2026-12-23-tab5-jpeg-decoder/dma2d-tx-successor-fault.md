# DMA2D TX successor fault on PR #78

Baseline `f65983c20c3f57462ffbd8cf608a04be6b391872`. Fixed head [edec1bcd](https://github.com/m5agent/esp32sim/commit/edec1bcdfefd2c1b6d504a61868112931b49ba78). [PR #78](https://github.com/m5agent/esp32sim/pull/78)

## Virtual-device validation

The ESP32-P4 rev 1.0 MMIO fixture starts M2M with a four-byte TX descriptor marked EOF and a CPU-owned successor. TX AUTO_WRBACK and CHECK_OWNER are enabled. RX uses one DMA-owned four-byte destination descriptor. The source word is `0x11223344` and the destination starts at `0xdeadbeef`.

The new regression failed against the baseline model with the destination still at `0xdeadbeef`. The fixed model copied `0x11223344`, returned the first TX descriptor to CPU ownership, latched that descriptor for EOF, and parked TX at the successor. TX raw was `0x7` (OUT_DONE, OUT_EOF, OUT_DSCR_ERR). RX raw was `0x0`, RX DW0 stayed `0x80000004`, and only TX asserted its interrupt source.

DMA2D now retains bytes from successfully completed TX descriptors when a later descriptor fails. The synchronous M2M model writes the available bytes, leaves the last RX descriptor DMA-owned, and stops the interrupted operation without issuing RX completion. TRM §6.4.9 assigns a descriptor error to the channel whose check failed. §6.4.10 describes completion of a marked TX descriptor separately from the end of the list. [ESP32-P4 rev 1.3 TRM](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf)

The first P4 suite run after the fix exposed an RX2 routing fixture that generated its RX interrupt via a null TX descriptor. The updated fixture uses valid TX data and an actual CPU-owned RX descriptor with CHECK_OWNER enabled. The routing, clear and reboot assertions passed on rerun.

Focused P4 test binary SHA-256 `15795c7d2a714a604568e4737ffeb04a00e5e056050a8cd7d290881c00627cec`. The fixture uses synthetic test data and executes through the P4 bus. The prior Tab5 firmware results are recorded separately in [the descriptor re-review](dma2d-rereview.md).

## Checks

Rust stable 1.100.1 on ARM64 macOS, with `CARGO_BUILD_JOBS=2`, `RUST_TEST_THREADS=2` and `CARGO_PROFILE_RELEASE_LTO=off`. Native Clippy emitted the existing Cargo manifest warning for the WASM crate.

- `cargo test --locked --release -p esp-periph dma2d` · **PASS**, 10 passed and 0 failed.
- `cargo test --locked --release -p esp-periph i2c` · **PASS**, 8 passed and 0 failed.
- `cargo test --locked --release -p esp32p4 --test jpeg` · **PASS**, 9 passed and 0 failed.
- `cargo test --locked --release -p esp32p4 --lib dma2d` · **PASS**, 4 passed and 0 failed.
- `cargo test --locked --release -p esp32s31 --lib dma2d` · **PASS**, 1 passed and 0 failed.
- `cargo clippy --locked --workspace --all-targets -- -D warnings` · **PASS**.
- `cargo clippy --locked --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings` · **PASS**.
- `ESP32SIM_ROM_DIR="$CI_ROMS" cargo test --locked --release --workspace -- --include-ignored --skip external_` · **PASS**, 2,388 passed and 0 failed, including all 48 CLI goldens.
- `git diff --check on worktree, follow-up commit and PR range` · **PASS**.
- `node tools/check-evidence-privacy.mjs` · **PASS**.

**NOT RUN on this head.** Tab5 application replay, physical hardware, production WASM runtime smoke and host platform tests. The prior application run completed 16 JPEG decodes with zero JPEG timeouts and still rebooted eight times after I2C0 store faults. Those are prior-head observations.

[Structured regression evidence](evidence/dma2d-tx-successor-fault-summary.json)

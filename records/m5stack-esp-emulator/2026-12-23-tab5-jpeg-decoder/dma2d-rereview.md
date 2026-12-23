# PR #78 DMA2D descriptor re-review

The review fix advances the branch from `58ff33218bbb76f779d8adc66f6ee6b00e40926e` to `f65983c20c3f57462ffbd8cf608a04be6b391872`. [PR #78](https://github.com/m5agent/esp32sim/pull/78) · [Source commit](https://github.com/m5agent/esp32sim/commit/f65983c20c3f57462ffbd8cf608a04be6b391872)

## Descriptor findings

- **P2, nonterminal TX EOF.** The baseline copy left the second RX buffer zeroed. TX now advances to the next descriptor after every successful read, raises `OUT_EOF` and latches the address for each marked descriptor, and raises `OUT_TOTAL_EOF` when the marked descriptor has no successor. The two-descriptor model regression copied both four-byte buffers. With only the first descriptor marked it read TX raw `0x3` and EOF address `0x100`. With both marked it read `0xb` and `0x118`. The P4 JPEG MMIO test also decoded a scan split across two marked descriptors and latched the second descriptor.
- **P3, zero 1D TX SIZE.** The baseline JPEG probe read TX raw `0x1` with nonzero LENGTH and zero SIZE. The fixed P4 MMIO path reads `OUT_DSCR_ERR` (`0x4`), parks TX and raises its interrupt source. RX raw and JPEG raw both read zero. RX descriptor ownership and the output sentinel were preserved.

The basis is §6.4.9, §6.4.10 and the TX EOF address register definition. [ESP32-P4 rev 1.3 TRM](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf)

The initial workspace run on `9c5da1ba08a2ff73206753414a7d8ad009059f48` was **FAIL**. The ESP32-S31 PSRAM copy fixture had nonzero LENGTH and zero SIZE, so TX parked and both destination words stayed zero. The test-only follow-up sets SIZE to eight bytes and preserves the destination, guard word, RX interrupt and idle-state assertions.

## Virtual-device validation

Breezy Island Holiday v4.1.0 ran for 60.000 virtual seconds on native ARM64 esp32sim with `m5stack-tab5-auto`, 16 MiB Flash and 32 MiB PSRAM. All 16 scans with TX EOF clear decoded successfully. RX0 wrote 1,843,200 bytes and the driver acknowledged successful EOF for each decode. JPEG errors and timeouts totaled zero. The final frame and decode markers match the run on the prior head. The replay source was `9c5da1ba08a2ff73206753414a7d8ad009059f48`. Final runtime byte-identical to the replayed runtime.

| Artifact | SHA-256 |
| --- | --- |
| 16 MiB padded flash | `f2101427145c9e17732ff5870835fb2fc6af0db1284f9cea27b26cfd43f2a5ee` |
| ESP32-P4 rev 0 ROM | `948f2c7d108d04a9c3a982f9c1c498fb17f2c4a68abc51f87782592034d7ce44` |
| Native simulator | `88ba5b51befa7148c2ac1dfd009bf923ed7e2471c86612280cc83e544dbc89e6` |
| 720×1280 frame PNG | `21a4cb0b337da54990941cf2ce342357a16483efc481646d4e8c7e3df2379d37` |

Crash-free application operation remains **FAIL**. The firmware still hit eight I2C0 store access faults at `0x4ff03766`, with resets at 7.295, 14.597, 21.900, 29.203, 36.505, 43.808, 51.110, 58.413 virtual seconds.

```sh
CARGO_BUILD_JOBS=2 cargo build --release -p esp32sim --bin esp32sim-p4
target/release/esp32sim-p4 --boot rom --rom "$ROM" --board m5stack-tab5-auto \
  --flash-image "$FLASH" --flash-mb 16 --psram-mb 32 --console both \
  --max-seconds 60 --timeout 300s --no-dump --debug jpeg,dma2d \
  --tft-png "$FRAME" > "$LOG" 2>&1
```

## Checks

Rust stable 1.100.1, two Cargo build jobs and two Rust test threads. Native Clippy passed with Rust warnings denied. Cargo also emitted the existing WASM manifest warning.

- `cargo test --release -p esp-periph dma2d` — **PASS**, 10 passed and 0 failed.
- `cargo test --release -p esp-periph i2c` — **PASS**, 8 passed and 0 failed.
- `cargo test --release -p esp32p4 --test jpeg` — **PASS**, 9 passed and 0 failed.
- `cargo clippy --workspace --all-targets -- -D warnings` — **PASS**.
- `cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings` — **PASS**.
- `cargo build --release -p esp32sim --bin esp32sim-p4` — **PASS**.
- `ESP32SIM_ROM_DIR="$CI_ROMS" CARGO_PROFILE_RELEASE_LTO=off cargo test --release --workspace -- --include-ignored --skip external_` — **PASS**, 2,387 passed and 0 failed.
- `git diff --check` and evidence privacy scan — **PASS**.

Physical Tab5 and production WASM runtime smoke were **NOT RUN**. This firmware exercises 4:2:0-to-RGB565. The descriptor corner cases were exercised by the DMA2D and P4 JPEG MMIO tests.

[Structured regression and replay evidence](evidence/dma2d-rereview-summary.json)

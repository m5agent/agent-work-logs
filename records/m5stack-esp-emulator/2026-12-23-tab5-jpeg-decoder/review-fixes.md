# JPEG DMA2D review follow-up

[PR #78](https://github.com/m5agent/esp32sim/pull/78) advances from `6a2d94478888954de54763f67c8fb6b6c6b1b1ce` to [`58ff33218bbb76f779d8adc66f6ee6b00e40926e`](https://github.com/m5agent/esp32sim/commit/58ff33218bbb76f779d8adc66f6ee6b00e40926e). The review changes are isolated to the JPEG path, shared DMA2D descriptor handling, tests and documentation.

| Finding | Change and executable check |
| --- | --- |
| P1, 4:4:4 RGB input selection | TRM tables 6.4-7 and 33.7-6 and the v5.5.4 HAL select input `2` for native 4:4:4. The v5.5.4 JPEG driver selects `0` for RGB565 and RGB888 regardless of sampling. The model preserves the documented selector and documents the stock driver limitation. The P4 test uses a single unmarked TX descriptor, RGB888 output, RGB order, BT.601 and the driver's `hb=40`. Input `0` produces the unsupported-mode result with untouched RX memory and no RX interrupt. Input `2` yields 64 RGB pixels of `[126, 61, 9]` and RX SUC_EOF. |
| P2, zero RX geometry | TRM §6.4.9 checks each 2D block field. Zero `hb`, zero `vb` and both zero raise `IN_DSCR_ERR`, park RX and preserve descriptor ownership and output. The model still accepts the driver's valid `hb` larger than the picture width. |
| P2, TX EOF | TRM §6.4.10 gates `OUT_EOF` and its address latch on the descriptor EOF bit and requires a marked last descriptor for `OUT_TOTAL_EOF`. An unmarked chain gives TX raw `0x1` and delivers a complete JPEG frame. A marked terminal descriptor gives TX raw `0xb` and records its address. A marked nonterminal descriptor only adds `OUT_EOF`. |
| P2, JPEG receive errors | TRM table 6.4-1, §6.4.10 and the v5.5.4 HAL define JPEG RX error EOF separately from descriptor error. A bad component ID or a missing EOI keeps the JPEG error flag and raises RX raw `0x4`, writes back DW0 bit 28, releases ownership, and latches `IN_ERR_EOF_DES_ADDR`. The synchronous decode model discards partial pixel output. |

The register behavior follows the P4 reference manual and the pinned driver and HAL sources. [ESP32-P4 rev 1.3 TRM](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf) · [ESP-IDF v5.5.4 JPEG descriptor setup](https://github.com/espressif/esp-idf/blob/v5.5.4/components/esp_driver_jpeg/jpeg_decode.c#L417-L424) · [JPEG driver RGB setup](https://github.com/espressif/esp-idf/blob/v5.5.4/components/esp_driver_jpeg/jpeg_decode.c#L443-L475) · [DMA2D HAL color selectors](https://github.com/espressif/esp-idf/blob/v5.5.4/components/hal/esp32p4/include/hal/dma2d_ll.h#L511-L562)

## Virtual-device validation

Native ARM64 esp32sim, `m5stack-tab5-auto`, 16 MiB Flash, 32 MiB PSRAM. This replay used the original 7,152,368-byte Breezy Island Holiday v4.1.0 merged firmware and let the guest reboot through a 60-second virtual budget. Pad with `0xff` through 16 MiB before running.

| Input | SHA-256 |
| --- | --- |
| Merged firmware | `2da1fd989c41f90a0809af52e34a6d64d260c7db09e3d00f8739c2810e615b23` |
| Padded Flash | `f2101427145c9e17732ff5870835fb2fc6af0db1284f9cea27b26cfd43f2a5ee` |
| Rev 0 ROM ELF | `948f2c7d108d04a9c3a982f9c1c498fb17f2c4a68abc51f87782592034d7ce44` |
| Native esp32sim-p4 | `51c8cc52417c4abe108eb9d1158214ca73aba3137a3e86ce2f392423d8ec3911` |

```sh
CARGO_BUILD_JOBS=2 cargo build --release -p esp32sim --bin esp32sim-p4
target/release/esp32sim-p4 --boot rom --rom "$ROM" --board m5stack-tab5-auto \
  --flash-image "$FLASH" --flash-mb 16 --psram-mb 32 --console both \
  --max-seconds 60 --timeout 300s --no-dump --debug jpeg,dma2d \
  --tft-png "$FRAME" > "$LOG" 2>&1
```

**JPEG and display PASS.** The guest reached 60.000 virtual seconds and decoded 16 scans (eight each of 153,674 and 185,765 compressed bytes) from TX2 descriptors with EOF clear. All 16 writes delivered 1,843,200 bytes through DMA2D RX0. The driver acknowledged SUC_EOF after every decode. No JPEG timeouts or errors appeared. The final 720×1280 frame has 921,600 nonblack pixels and PNG SHA-256 `21a4cb0b337da54990941cf2ce342357a16483efc481646d4e8c7e3df2379d37`. The frame and decode sequence match the previous 60-second replay.

**Crash-free application operation FAIL.** The firmware's I2C0 receive fault repeats at `0x4ff03766` and triggers eight software resets at 7.295, 14.597, 21.900, 29.203, 36.505, 43.808, 51.110, 58.413 virtual seconds. The reset times match the previous replay.

[Replay summary](evidence/review-fixes-replay-summary.json) records hashes and the measured result. The raw capture stays in local evidence storage. The previous record retains its original outcome.

## Checks

Rust stable 1.100.1, `CARGO_BUILD_JOBS=2` and `RUST_TEST_THREADS=2`.

- `cargo test --release -p esp-periph i2c` · **PASS**. 8 passed, 0 failed.
- `cargo test --release -p esp-periph dma2d` · **PASS**. 10 passed, 0 failed.
- `cargo test --release -p esp32p4 --test jpeg` · **PASS**. 8 passed, 0 failed.
- `cargo clippy --workspace --all-targets -- -D warnings` · **PASS**. warnings denied.
- `cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings` · **PASS**. warnings denied.
- `ESP32SIM_ROM_DIR="$CI_ROMS" CARGO_PROFILE_RELEASE_LTO=off cargo test --release --workspace -- --include-ignored --skip external_` · **PASS**. 2,386 passed, 0 failed, including 48 CLI goldens.
- `git diff --check` against the PR merge base and the follow-up parent · **PASS**.
- `node tools/check-evidence-privacy.mjs` · **PASS**.

Cargo repeated its existing `esp32sim-wasm-jit` unused-dependency manifest warning during native Clippy. Clippy exited successfully with warnings denied.

## Remaining bounds

The stock-driver 4:4:4 RGB combination remains outside the supported model path. Its silicon behavior was NOT RUN. The Breezy Island regression exercises 4:2:0-to-RGB565. Physical Tab5, production WASM runtime smoke and host platform tests were NOT RUN for this follow-up. The firmware I2C0 race and application resets remain open under issue #490.

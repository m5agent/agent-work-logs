# Core P4X independent re-verification

The review used the exact PR heads in the [execution record](run.json). The emulator PR was three commits ahead of the fork point and 62 commits behind current main. The current-main merge was local and conflict-free.

## Findings

- **Blocker, archive**. The archive verifier exits 1 on size mismatches for `README.md` and `build-records/rebuild-2026-12-04-corep4x.md`. The indexed bytes are 14,898 and 3,629. The files contain 14,934 and 3,634 bytes. Both SHA-256 entries are stale. Regenerate the two index entries and run the verifier on a fresh LFS checkout.
- **Should fix, emulator**. The rev3 RX2 route works, but interrupt status word 4 reads zero while PPA/DMA2D RX2 drives the programmed CLIC input. IDF v6.1 defines that read-only word at offset 0x220. Return source 133 at bit 5 independently of map configuration. The [controller probe](code/controller-probe.rs) uses the PR's PPA transaction and reads the status through guest MMIO. Writing the map to zero moved the pending level from external input 25 to external input 0. Chip reset cleared the map and both pending inputs.
- **Should fix, emulator evidence**. The shipped UserDemo replay taps a gesture-driven startup page. A post-Ethernet [swipe](evidence/swipe-replay.txt) yielded 34 CST3530 reads and 34 report acknowledgements in a controller trace, but the final screen was byte-identical to an idle capture. A faster swipe yielded 44 reads and 44 acknowledgements with the same screen. Keep the boot and USB-PHY results and qualify UI navigation with a guest-visible redraw.

## Verification

Rust 1.100.1 on a 10-CPU Apple Silicon host. Both trees used `cargo build --release --bins`. Native and wasm Clippy passed with the requested flags. `cargo test --release --workspace -- --include-ignored --skip external_` initially stopped on missing S31 ROM after 1,750 passes. Re-running serially with the pinned S31/C3 SDK ROMs and the pinned demo assets passed 2,184 tests with 35 filtered out. The six rollout ROMs matched their recorded manifest hashes before the final run.

All seven archive merged images matched the index and their component segments at the recorded flash offsets. All 35 Core P4X LFS files materialized. The firmware path/identity scanner reported zero private path or identity matches. The public verifier's two errors were document entries.

Native display, touch, multi-touch, RTC, battery and IMU Arduino captures identified board 31 and matched the fixture source. Touch drag and release gave distinct guest frames. The RTC tap programmed 2026/11/04 12:34:56 and the display advanced to 12:35:03. Battery showed 75%, 3900 mV and 650 mA charge limit. The IMU model delivered its stationary sample through I²C and the guest displayed −1.00 g on Z. The factory image logged the Core P4X project identity and v3.1 silicon. It does not emit the Arduino M5GFX numeric detection marker. After the Ethernet failure it observed USB_PHY_SEL=1 and skipped the prompt. The UI produced a visible DSI frame and the guest continued to acknowledge I²C touch reports. Navigation remains partial.

Reproduce the four scripted Arduino runs with `tools/corep4x/run.sh` and `tools/corep4x/check.py`, using the archive checkout and the rev3 ROM. For RTC and battery use the same CLI with the corresponding merged image and 12 virtual seconds. The RTC tap was `4.0 touch 240 420 1` then `4.2 touch 240 420 0`. For UserDemo use the CLI with the merged image, 10 virtual seconds, `--debug i2c`, `--tft-png` and the archived swipe replay.

Five alternating main/merge pairs and five interleaved main/main pairs per workload. P4 used the repository-pinned rev1 and rev3 SMP hello segments and a four-second guest interval. S3 used the pinned Pocket Tank model and firmware and an eight-second guest interval. Each run measured `/usr/bin/time -p` user CPU and compared guest instruction counts and stdout SHA-256. The medians were 2.96→2.96 s for rev1, 2.95→2.81 s for rev3 and 9.84→9.83 s for S3. The maximum absolute control-pair differences were 8.12%, 7.88% and 7.02%. Batch-start one-minute load stayed below 10. See [all samples](evidence/benchmark-summary.txt).

Physical hardware, browser execution and external-input tests were outside this verification. Both PRs remain mergeable after the listed fixes.

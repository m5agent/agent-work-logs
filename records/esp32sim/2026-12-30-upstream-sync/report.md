# Selective upstream integration

All guest results below are virtual-device validation on macOS arm64. The M5Stack fork base `cfaf1f6c5c997c7707c95a58b53606891db263bf` has the same Git tree as the old platform pin `34bbe61f3d6f1f06a0e7b1b77314521205d61a97`. The source changes are grouped by dependency, with the classic ROM prerequisite and linked-UART tests at the end. No golden file was changed.

| Group | Last commit | Coverage |
| --- | --- | --- |
| Instruction and UART behavior | `492c3d33` | Upstream #532, #478, #508 and #534. Preserve the P4 low-power path, RS485 and service isolation. |
| Execution and idle scheduling | `c49e4756` | #502, #503, #537, #543, #544, #521, #489 and #526. Keep board-specific wake sources and configurable PSRAM. |
| Peripherals, external boards and integration tests | `ae609f38` | #517, #516, #529, #535, #506, #490, adapted #540 coverage, #440 and two UART1 wake regressions. Keep existing GPIO feedback, I²C collision handling, Tab5 ADC slots and SPI descriptor state. |

These numbers refer to [mikroverk/esp32sim](https://github.com/mikroverk/esp32sim). A preliminary SPI port failed the split DMA descriptor test. The integrated port keeps the partial cursor and queued bytes. A classic UART test initially failed to compile without the interrupt-enable hold constant. Porting #440 restored the missing behavior. The ROM and guest comparisons are in [cpu.md](evidence/cpu.md). The separate UART TX timing experiment for #531 is excluded because the existing Atech regression no longer matched. The committed Atech goldens passed unchanged.

## Reproduce the camera path

Use the [prior platform](https://github.com/m5agent/m5stack-esp-emulator/commit/a99d0bc2371a51b483d5a019c5d6155773446d59) and the [new pin](https://github.com/m5agent/m5stack-esp-emulator/commit/c0c81c8358f75f73b5f824fdd67200d7803a1355). Build each with `scripts/bootstrap-esp32sim-runtime.py` using its lock, the matching local simulator checkout and the pinned ROMs. Both used service patch `61b52cbb5f44e96c5c2f48bd98604ccd788772c754342b9046899565e59cabc7`. Create an isolated Device Service with cloud connectivity disabled. Using the authenticated `/api/v1` endpoints, post the unmodified AtomCamJanken v0.7.6 merged binary to artifacts, create firmware for `atoms3r-cam`, then a session with runtime `esp32sim`. Read serial until the second panic or the first inference. Retrieve the manifest, serial, frames and logs ZIP, check CRCs and stop with `purge=0`. Both runs released mutable Flash.

On the old build the embedded JPEG path faulted twice at PC `0x42111473`, EXCVADDR `0x820c397e`. The S3 decoder previously missed MV.QR and reached a MAC16 load. The integrated change supplies the vector instruction. Both the new native and browser runs reported `one` at 0.999965, sensor PID 0x9b, `JANKEN ready` and `no_hand`. See [exact hashes and serial observations](evidence/camera.json). This is a startup check. Live gestures, optical quality and long-run stability were outside its scope.

For the browser run, build the pinned WASM with `platform/tools/bootstrap_browser_runtime.py` and export with `platform/tools/build_public_site.py`. Supply the esp32sim, LittleFS, workbench TLS and legacy probe fixture inputs. In a local static export, choose AtomS3R-CAM, browser mode, engine esp32sim and the same local file. No Device Service session was used by the browser. One camera packet was seen and no Worker or iframe remained after stop.

The first export omitted the fixture inputs, and Cardputer timed out before its probe ran. Re-exporting with the probe assets restored the workbench path. Set M5_BROWSER_SITE to that isolated export and M5_BROWSER_EVIDENCE to a private output directory, then run `node platform/tests/test_public_esp32sim_board_guest.mjs`. [The 22 cases](evidence/browser.json) record exact firmware and ROM identities, a sample of inputs and outputs, and Worker counts. All used the esp32sim engine. This does not qualify every board or validate display color accuracy.

## Firmware and host checks

* ESP-IDF 5.5.5 built the first four UART0 images from `docs/evidence/uart-rx-timeout/build-rxcount.sh`. Set ESP32SIM_ROM_DIR and ESP32SIM_UART_RXCOUNT_DIR and run `cargo test --release -p esp32sim --test uart_rx_timeout -- --include-ignored`. [Each chip](evidence/rx.json) counted 1,000 bytes and nine events including one timeout at thresholds 1 and 10. The two-byte input produced one timeout. No physical measurements were made.
* With Rust 1.100.1, release debug 0, LTO off, 16 codegen units, both Clippy checks with warnings denied passed. The evidence privacy check passed. `cargo test --release --workspace --no-fail-fast -- --include-ignored --skip external_` with the demo ROMs passed 2,598 tests and filtered 41. See the separate ARM64 and Rosetta checks for selected external fixtures. Counts overlap.
* The production browser module built with Rust 1.99.1 passed 13 demo manifests plus JIT handoff. The separate JIT test module exhausted the Node 22 heap. On Node 26.14.0, `tools/wasm-jit-test.sh` passed 111,126 differential cases and 24 GPIO cases.
* Platform Python 3.12 discovery ran 2,734 tests with 11 skips and no failures. The initial run crossed a pin change and saw mismatching revisions plus one five-second GPSPI harness timeout. Both focused reruns and the full rerun passed. The runtime, peripheral, QEMU profile and project snapshot checks and Node contracts passed. The documentation checks initially caught the status page line budget, mismatched review date and stale generated snapshot. After updating the dated entry and regenerating the snapshot, all 51 documentation checks passed.

An additional Rust 1.101.0 check passed WASM Clippy. Native all-target Clippy on the pinned revision reported items_after_test_module in esp-periph/src/i2c/m5.rs, an unchanged file from the base. This affects the test layout. The native Clippy pass above is for Rust 1.100.1.

[The test-only follow-up](evidence/cpu.md#rust-11010-follow-up) at `caadea5db95d3f7b6df49fa3dc852628d73e98ed` passed both Rust 1.101.0 Clippy gates, 212 peripheral tests and a fresh four-chip UART firmware run. The platform source pin under test remains `ae609f38`.

## CPU samples and limitations

Build `cargo build --release -p esp32sim --bins` at both commits with the release settings above. Use the [recorded arguments](evidence/bench.json) with the same images and ROMs. The baseline is fork-base and the candidate is sim. Three alternating pairs matched both instruction counts and the stdout SHA-256 in every workload. Median host user CPU seconds were 0.79 → 0.77 for S3 hello, 8.29 → 0.13 for C3 hello, 3.56 → 0.12 for C6 hello and 4.93 → 4.54 for pocket-tank. The hello runs cover 30 emulated seconds, pocket-tank two. The host was shared. The idle-heavy C3/C6 results should not be extrapolated to application throughput, wall-clock latency or silicon.

To roll back, restore the previous native lock and browser pins together and rebuild. No deployed runtime was replaced during this validation.

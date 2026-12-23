# Repository-check follow-up

This execution used the source commit and native firmware validation described in the [original report](report.md). The full workspace rerun used release optimizations with link-time optimization disabled to limit shared build time. The original StickOS and hello evidence used stock release binaries. The change is proposed in [PR #77](https://github.com/m5agent/esp32sim/pull/77).

- `PASS` — WASM Clippy. `cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings` exited 0.
- `PASS` — Release workspace suite with LTO disabled. `ESP32SIM_ROM_DIR=roms CARGO_PROFILE_RELEASE_LTO=false cargo test --release --workspace -- --include-ignored --skip external_` exited 0. 2,380 passed, 0 failed, 0 ignored, 38 filtered.
- `PASS` — S3 native virtual quanta suite with LTO disabled. `CARGO_PROFILE_RELEASE_LTO=false ESP32SIM_VQ_NATIVE=1 cargo test --release -p esp32s3 --test machine --test virtual_stops` exited 0. 48 passed, 0 failed, 0 ignored, 0 filtered.
- `PASS` — Native workspace Clippy. `cargo clippy --workspace --all-targets -- -D warnings` exited 0.
- `PARTIAL` — Stock release workspace suite. Stopped the fat-LTO compile after 14 minutes before any suite tests executed. The firmware replay and CPU benchmarks used stock release binaries.

[Machine-readable check results](evidence/repository-checks-summary.json)

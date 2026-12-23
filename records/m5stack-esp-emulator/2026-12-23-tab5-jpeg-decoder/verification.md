# Additional verification

The default release build produced the binaries used for the original firmware replay and the performance control. Native workspace and WASM JIT Clippy passed with warnings denied using Rust stable 1.100.1. The branch diff, evidence privacy scan and branch size checks passed.

## Native hello controls

The S3, C3, C6 and P4 hello demos each ran for 30 virtual seconds on both native release binaries. Three paired runs alternated base and candidate. ROM, bootloader, partition table and app were selected from the corresponding checked-in manifests and pinned ROM bundle. The consoles, retired instruction counts and simulated cycles matched for each pair.

| Demo | Base median user CPU, s | Candidate median user CPU, s |
| --- | ---: | ---: |
| S3 | 0.55 | 0.58 |
| C3 | 4.75 | 4.72 |
| C6 | 3.01 | 3.03 |
| P4 | 26.22 | 26.06 |

[Samples and execution counters](evidence/hello-benchmark-summary.json)

## Platform preflight

The host platform checkout ran 2,605 Python tests. The initial run recorded 6 failures and 6 errors from a missing LittleFS verifier and the default Node version's rejection of `--experimental-default-type=module`. A targeted retry using LittleFS 0.19.0 and Node 22.23.5 passed all 101 tests in the five affected modules. Runtime coverage, the peripheral catalog, QEMU profiles and the generated project snapshot all passed their check commands.

## Rust workspace regression

The release workspace suite passed 2,379 tests with zero failures, including all 48 selected CLI golden cases. Cargo used two build jobs, two test threads and disabled LTO for this broad run. The exact firmware replay and hello controls used the default release build settings.

```sh
CARGO_BUILD_JOBS=2 CARGO_PROFILE_RELEASE_LTO=off RUST_TEST_THREADS=2 \
  ESP32SIM_ROM_DIR="$CI_ROMS" cargo test --release --workspace -- --include-ignored --skip external_
```

## P4 WASM smoke

The production WASM build completed at 7,905,629 bytes and passed the section check. The Node smoke runner passed the JIT handoff check and `p4-hello`, `p4-c6-hosted` and `p4-lcd35-synth`. The LCD35 case emitted 296 binary frames. The exact Breezy Island replay was native.

```sh
CARGO_BUILD_JOBS=2 tools/wasm-build.sh
node tools/check-wasm-sections.mjs web/wasm/esp32sim.wasm
ESP32SIM_ROM_DIR="$CI_ROMS" node tools/wasm-test.mjs p4-hello p4-c6-hosted p4-lcd35-synth
```

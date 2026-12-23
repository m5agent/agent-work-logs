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

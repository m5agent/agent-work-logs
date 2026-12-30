# Two ESP32-S3 firmware regressions

2026-12-30 · PASS for the two probes · code_change · virtual-device validation

Two independent fixes were tested against [mikroverk/esp32sim](https://github.com/mikroverk/esp32sim/commit/b198e6ee32924bc052026513141861bb2e470c58) on macOS arm64.
The first restores indexed vector word loads and stores. The second maps the exact startup heap reservation used by ESP-IDF with a 16 KiB DCache.

| Input | Native baseline | Native head | Production WASM head in Node |
| --- | --- | --- | --- |
| indexed.S | Unimplemented at 0x40380036 | [42cfe2c1](https://github.com/m5agent/esp32sim/commit/42cfe2c1baabeea7165417f35d5fffa406baca4a) emitted LSOK and stored 0x12345678 | LSOK |
| cache.S | StoreProhibited at 0x3c000024 | [ba6c1438](https://github.com/m5agent/esp32sim/commit/ba6c1438e258a136097b7428955cb26436d05f48) emitted CHOK after a successful readback | CHOK |

Each result covers JIT on and off. The native harness exits after observing the UART token or the fault. Node releases each emulator. Physical hardware, browser UI and cache timing were outside this CPU and bus test. No service was deployed. The commits above contain the patches. No binary is distributed.

See the [report](report.md), [machine-readable record](run.json) and [rebuildable probes, hashes and paired CPU samples](code/README.md).

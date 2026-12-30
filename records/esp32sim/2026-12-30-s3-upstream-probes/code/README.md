# ESP32-S3 indexed words and cache heap

Virtual-device validation on 2026-12-30 with two independent changes against [mikroverk/esp32sim at b198e6ee](https://github.com/mikroverk/esp32sim/commit/b198e6ee32924bc052026513141861bb2e470c58). The host was macOS ARM64. Each probe ran on the base and on the single commit named for that probe. Each native invocation created its own emulator process and exited. No real board, physical cache timing or complete end-user application was tested.

## Indexed vector words

[42cfe2c1](https://github.com/m5agent/esp32sim/commit/42cfe2c1baabeea7165417f35d5fffa406baca4a) separates the two selector fields of EE.LDXQ.32 and EE.STXQ.32 and implements their indexed word accesses. [indexed.S](indexed.S) enables coprocessor 3, seeds Q0, loads a word through lane 6, stores it at a different address, then compares the result. The test uses app boot on a bare S3 with 8 MiB flash and 2 MiB PSRAM.

| Revision | Execution | UART0 and data path |
|---|---|---|
| Base | JIT enabled and disabled | FAIL. UART0 emitted `L`. The simulator stopped at PC `0x40380036` on `ee.ldxq.32 q2, q0, a4, 0, 6` (word `0xe0723d4e`) as unimplemented. Exit 1 in both runs. |
| 42cfe2c1 | JIT enabled and disabled | PASS. UART0 emitted `LSOK`. `ee.stxq.32` at `0x40380041` stored `0x12345678` at `0x3fca0014`. The guest compared the readback and the emulator memory dump confirmed it. Exit 0 in both runs. |

The initial exploratory build used a test buffer aliased to the code. The recorded app moves that buffer into another SRAM bank. Only the image identified below was used for the table. The first native Clippy pass reported an identity operation in a test assertion. The final version eliminates it.

## Occupied DCache heap

[ba6c1438](https://github.com/m5agent/esp32sim/commit/ba6c1438e258a136097b7428955cb26436d05f48) handles the ESP-IDF 16 KiB DCache startup reservation. [cache.S](cache.S) boots through the S3 ROM and the upstream hello bootloader, calls the actual mask ROM function `Cache_Occupy_Addr(0x3c000000, 0x4000)`, then writes and reads the heap. The board and memory sizes match the indexed-word probe.

| Revision | Execution | UART0 and data path |
|---|---|---|
| Base | JIT enabled and disabled | FAIL. `CH` followed by StoreProhibited at `0x40380034`, EXCCAUSE 29 and EXCVADDR `0x3c000024`. Exit 1. |
| ba6c1438 | JIT enabled and disabled | PASS. `CHOK` only after the guest read `0x12345678` from `0x3c000024`. Exit 0. |

Both binaries reported OCCUPY_CTRL, ADDR, SIZE as `3`, `0x3c000000`, `0x400` through the EXTMEM register dump. The head's additional memory-dump run confirmed `0x12345678` at the target. Dumping that address before boot produces a diagnostic read fault because the heap has not yet been reserved. The recorded control uses the controller registers for observation instead. An earlier probe image without flash-mapped sections aborted in the second-stage bootloader before executing the probe. The recorded image includes DROM and IROM sections.

The model recognizes the exact startup reservation. Arbitrary reservations, line replacement, eviction and physical behavior remain outside the test. The guest follows [ESP-IDF v5.5.5 startup](https://github.com/espressif/esp-idf/blob/v5.5.5/components/esp_system/port/cpu_start.c#L757-L760) and the [heap layout](https://github.com/espressif/esp-idf/blob/v5.5.5/components/heap/port/esp32s3/memory_layout.c#L99-L101). The bundled second-stage bootloader identifies itself as ESP-IDF v5.5.4.

## Reproduction

Use Espressif xtensa-esp-elf esp-14.2.0_20260121 and esptool.py 4.14.0. Set PROBES to the absolute directory containing this README. From the matching simulator checkout run the following. Set REV to base or head and CASE to indexed or cache. Run each case on the base and its own branch.

```sh
out=$(mktemp -d)
sh "$PROBES/build.sh" "$out"
tools/fetch-demo-assets.sh --no-linux
CARGO_PROFILE_RELEASE_DEBUG=0 CARGO_PROFILE_RELEASE_LTO=off CARGO_PROFILE_RELEASE_CODEGEN_UNITS=16 cargo build --locked --release -p esp32sim --bin esp32sim
sh "$PROBES/run.sh" target/release/esp32sim "$out/$CASE.bin" "$REV"
```

For a separate WASM check on the matching head, use the production module through the C ABI in Node. The script checks the UART marker with JIT disabled and enabled and deletes each emulator. Node v26.14.0 ran the indexed image on 42cfe2c1 and reported `LSOK` in both modes at 2,000,000 instructions. The cache image on ba6c1438 reported `CHOK` in both modes at 1,999,952 instructions. These counts are at the end of a run slice. Browser UI, Worker and iframe handling are outside this probe.

```sh
tools/wasm-build.sh
node "$PROBES/wasm-probe.mjs" "$out/$CASE.bin"
```

## Input and runtime SHA-256

Native comparisons used Rust 1.100.1 and the listed release overrides. WASM and the workspace checks used stable Rust 1.101.0. Binary hashes identify the exact builds used. Different host toolchains and build directories can change the binary hashes.

| Artifact | SHA-256 |
|---|---|
| indexed.bin, 160 bytes | `ff98490badc4214fc153c5298b8a32e63e398b36685a3ae7dee2ae53b716c22b` |
| cache.bin, 65,616 bytes | `82c74b9a1f5ad2637a5d2ddec081f5ae47d46bcde512cbaf1d858a736228e18a` |
| S3 revision 0 ROM ELF | `c0ce0f338d1de1bdc6efbef1591779a2a42c1ab7d759d3c6ae8ae63a7dd34cfd` |
| hello-bootloader.bin | `7efecb4df4463ece11ab286068a505ecd174f66fd4aacc53d887fcb9c18f0579` |
| hello-ptable.bin | `7f00b6c042a89b15b0cac534f82ed988caf29278ff5700b0c511eb1b5bb7c820` |
| Native base | `40fd7497772f5bb4d328405506f9a5acd47c28ff4fda1b5c6481113aeb7c51cc` |
| Native indexed | `e3d27d01dd50f7c850e834355d308a6300ca4976b27b23941a2183511d357249` |
| Native cache | `e5f58ded20601147c9255f3de43282ced22bd55d5aa9ef068aca4a17f6cd6bbf` |
| WASM indexed | `517998b18254d4faa3df881b3e307aa222c6589fe7a8a73ea802d2da00dbd980` |
| WASM cache | `0b629af5e7ea33cc0e9956d6fb264ca80dacc900562a7b8e347ac6eb6b5c833e` |

## Performance checks

Each sample set has three paired runs in alternating order on a shared host. S3 hello, C3 hello and C6 hello ran for 30 emulated seconds each, pocket-tank for two. Instruction counts and stdout hashes matched in every pair. The table gives median user CPU seconds. Concurrent builds and other tests were running, so small differences cannot be assigned to either patch.

| Patch | S3 hello | C3 hello | C6 hello | pocket-tank |
|---|---|---|---|---|
| [Indexed summary](indexed-bench-summary.json) | 0.72 → 0.71 | 0.12 → 0.11 | 0.09 → 0.11 | 4.37 → 4.53 |
| [Cache summary](cache-bench-summary.json) | 0.81 → 0.83 | 0.13 → 0.12 | 0.09 → 0.10 | 4.78 → 4.72 |

The summaries retain each invocation's flags, user time, instruction counts and stdout SHA-256. Run `tools/fetch-pocket-tank.sh` before replaying its flags. The initial harness passed an unsupported zero-PSRAM flag to the C3 and then expected dual-core counts on single-core output. The recorded comparisons omit the unsupported option and handle both output formats.

## DCache test name and final head replay

On 2026-12-30, [3d35d214](https://github.com/m5agent/esp32sim/commit/3d35d21411337074fa72c89ba097030fd28311e0) renamed one hermetic test in `esp32s3/src/bus/tests.rs`. Its name had matched the CI substring filter `--skip external_`. On ba6c1438 the focused run included the test, while the release workspace run passed 2,888 and filtered 46. The renamed test ran under the same filter on 3d35d214. All 199 ESP32-S3 library tests passed with zero filtered, and both Clippy checks passed again. The full workspace rerun on 3d35d214 passed 2,889 tests with 45 filtered, including all 55 selected golden tests.

For virtual-device validation, the same `build.sh`, `run.sh` and `wasm-probe.mjs` reproduced the original `cache.bin` with SHA-256 `82c74b9a1f5ad2637a5d2ddec081f5ae47d46bcde512cbaf1d858a736228e18a`. The S3 profile, ROM, bootloader and partition table were unchanged.

* The original native b198e6ee binary still produced `CH` and StoreProhibited at PC `0x40380034`, EXCCAUSE 29, EXCVADDR `0x3c000024`. Both JIT modes exited 1.
* In a fresh target directory with Rust 1.100.1 and the same release overrides, rebuilding ba6c1438 and 3d35d214 produced byte-identical native executables with SHA-256 `ff28d448d2a56d180cb986ca6ccccfb786371914191d535dcd083727019181f9`. This second build differs from the initial native executable identified above. Both rebuilt revisions produced `CHOK` with JIT enabled and disabled and exited 0. At 3d35d214 the controller reported OCCUPY_CTRL `3`, ADDR `0x3c000000` and SIZE `0x400` after the guest readback of `0x12345678` from `0x3c000024`.
* The production WASM module retained SHA-256 `0b629af5e7ea33cc0e9956d6fb264ca80dacc900562a7b8e347ac6eb6b5c833e` at 3d35d214. Both Node JIT modes produced `CHOK` at the end of the 1,999,952-instruction slice. All guest processes exited and the Node harness released its emulator instances.

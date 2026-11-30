# StopWatch stock UIFlow2 readiness

UIFlow2 v2.5.3 and v2.5.5 both reached the 466×466 `OFFLINE / DEVELOP` home screen. Button A opened `COMMON SETTING`, and a touch at panel coordinate (340, 242) changed the displayed brightness. The firmware images remained byte-identical to the input artifacts. All guest executions below are virtual-device validation.

## Why the previous run timed out

The previous runner waited for a frame and the serial expression `V2\.5\.3|UIFlow`. The stock image rendered home without printing that marker. On the exact original WASM build, each timestamped I2C line and each ROM entry came from two tagged streams. UART0 and USB Serial/JTAG each emitted one `rst:0x1 (POWERON)` and one `entry 0x403c8890`. The direct native run also had one entry on UART0 and no reset diagnostic. The preceding report's reset and stall were interpretations of the combined transcript and readiness predicate. [Original v2.5.3 replay](evidence/wasm-original-v253.summary.json).

Both stock images hit the warning path in `i2c_master_get_bus_handle()` with `a7=1` on core 0. In their IROM disassemblies the driver saves the port argument from `a2` in `a7`, loads the warning string and returns `ESP_ERR_INVALID_STATE` (0x103). The return PCs point into M5GFX's internal I2C acquisition, which checks whether an ESP-IDF handle already owns the bus before configuring it. The source treats an unoccupied port as the normal first-use case. StopWatch wires I2C1 internally on GPIO47 SDA and GPIO48 SCL. The external I2C0 path uses GPIO10 SDA and GPIO11 SCL. The warning timestamp was 907 ms on v2.5.3 and 931 ms on v2.5.5 in the original workbench. Physical hardware was not exercised. [Breakpoint evidence](evidence/i2c-port-breakpoints.summary.json) · [M5GFX I2C acquisition](https://github.com/m5stack/M5GFX/blob/9bcedf4e19d4cab7a0793de0598ae5390b4689fe/src/lgfx/v1/platforms/esp32/common.cpp#L1934-L1975) · [M5Unified board pin table](https://github.com/m5stack/M5Unified/blob/8530f5377d782e4a25a6c482de2e71c3f75ca8eb/src/M5Unified.cpp#L103-L115) · [ESP-IDF v5.5.5 driver](https://github.com/espressif/esp-idf/blob/v5.5.5/components/esp_driver_i2c/i2c_master.c).

During native v2.5.3 startup the same guest issued 319 I²C starts to M5PM1 at 0x6e, 69 to M5IOE1 at 0x4f, and 303 to CST820 at 0x15 in 3.5 guest seconds. The board remained powered while the expander drove panel power and reset through three active-state transitions. The guest continued to read the I2C devices and draw the panel. [Power and I2C trace summary](evidence/i2c-and-power.summary.json).

## Regression change

The fork adds `tools/stopwatch-stock-workbench.mjs` at `7d87cdeff49a39e2d39f08f1514443e7227ebb16`. It verifies the firmware hashes, the 16 MiB Flash / 8 MiB PSRAM interpreter profile, the three application screens, the GPIO2 and touch edges, one boot per console stream, and zero dedicated runtime Workers after Stop. OCR checks the expected application text so neither a first frame nor a clock update can stand in for the expected input response. The fork workbench now initializes and labels the visible panel as 466×466 at all rotations. The scanout and emulation code are byte-identical.

## Reproduction and identity

- Images are the unmodified M5Burner v2.5.3 and v2.5.5 merged downloads. SHA-256 values are in [run.json](run.json). Each embeds ESP-IDF `v5.5.5-dirty`.
- Original mixed Pages export uses fork `4cbb3e94091442386cea09aa2f1287725c1b995e`. Rust 1.99.1 rebuilt the module from `c725503807a458cb817bfe980c787e9f6b15fa3d` with the repository's `wasm-rustflags.sh` policy. Its SHA-256 exactly matched the original module and the exported manifest's pinned hash. The fresh private export used Pages exporter source `ed2db6c9f12716bc15d3f9f57e869f671588e480`.
- Native S3 interpreter used the `m5stack-stopwatch` profile, 16 MiB Flash, 8 MiB PSRAM, `--boot rom --no-jit --console uart0 --max-seconds 7`. Independent runs captured home, settings after a 220 ms Button A pulse at 4.5 s, and brightness after a 180 ms touch at 5.6 s. v2.5.3 and v2.5.5 traces are in [native v2.5.3](evidence/native-v253.summary.json) and [native v2.5.5](evidence/native-v255.summary.json).
- Run the fork test with Node, the exported site URL ending in a slash, a Playwright module path, a PNG OCR executable path, an evidence directory, and both firmware paths. It uses Chrome and records the browser's guest clock. The output directory contains private raw frames and public hash-only summaries.
- Original and freshly exported browser lanes passed both stock images. [Original v2.5.5](evidence/wasm-original-v255.summary.json) · [Rebuilt v2.5.3](evidence/wasm-rebuilt-v253.summary.json) · [Rebuilt v2.5.5](evidence/wasm-rebuilt-v255.summary.json).

## Device Service

Both stock images passed home, Button A, and touch in dedicated Device Service sessions using the fork `c7255038` and the service-control overlay pinned by host source `07171370aeaf49c2e96bf12b666a7a626830cf13`. The original image bytes were imported through the service. The evidence ZIP, controller checkpoint, and 466×466 frames were collected before Stop with `purge=0&retain_flash=0`. An earlier bare-CLI service trial reached home but returned HTTP 409 on the overlay-only `button` operation. Installing the pinned overlay in the isolated runtime corrected the test setup. [Service v2.5.3](evidence/service-v253.summary.json) · [Service v2.5.5](evidence/service-v255.summary.json).

The report retains frame and serial hashes while excluding raw images containing the guest's presented device identifier. Deployment and the browser default change are outside this run.

## Fork regression

| Gate | Result |
| --- | --- |
| Release Rust workspace | 2,047 passed |
| Native and WASM Clippy | PASS with warnings denied |
| Instruction sentinels | 4/4 with matching serial SHA-256 and instruction counts over two runs |
| StopWatch S3-B | 17 PASS and the known audio documentation defect |
| CoreS3 docs | 15/15 PASS |
| Cardputer-ADV docs | 11/11 PASS |
| Tab5 | 25 PASS, 1 documentation defect, and 2 cases without a matching sketch |
| WASM | 16/16 manifest boots, timing and BLE ABI checks, and both stock StopWatch workbench replays |
| Fork workbench | 11/11 StopWatch and touch contract checks |

[StopWatch](evidence/stopwatch-s3b.summary.md) · [CoreS3](evidence/cores3.summary.md) · [Cardputer-ADV](evidence/cardputer-adv.summary.md) · [Tab5](evidence/tab5.summary.json) · [Sentinels](evidence/instruction-sentinels.summary.json).

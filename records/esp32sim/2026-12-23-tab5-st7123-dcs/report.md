# Tab5 ST7123 DCS initialization and display ID

This fix addresses [#485](https://github.com/m5agent/m5stack-esp-emulator/issues/485) and [#489](https://github.com/m5agent/m5stack-esp-emulator/issues/489).
The base is `3266dad3a5a506ff530ff2752d913a9bff5560ca` and the fix is [5f536f223927b1428c8cc4c0a9967b5119811091](https://github.com/m5agent/esp32sim/commit/5f536f223927b1428c8cc4c0a9967b5119811091).
The baseline TabChess review is available as a [previous record](../../m5stack-esp-emulator/2026-12-23-tabchess-st7123-no-frame-attribution/report.md).

## Virtual-device validation

| Firmware | Runtime | Guest seconds | Sleeping / on | Scans / reads | Non-black pixels |
| --- | --- | ---: | --- | ---: | ---: |
| CORE5 0.9.20 | before | 5.080 | true / true | 244 / 0 | 0 |
| CORE5 0.9.20 | after | 5.060 | false / true | 244 / 0 | 921,600 |
| TabChess 0.7.1 | before | 5.020 | true / true | 235 / 0 | 0 |
| TabChess 0.7.1 | after | 5.100 | false / true | 242 / 0 | 881,221 |
| Fallout 1 CE (BYO-DAT) 1.0.0 | before | 5.020 | true / false | 0 / 1 | No frame |
| Fallout 1 CE (BYO-DAT) 1.0.0 | after | 5.040 | false / true | 273 / 1 | 921,600 |

- CORE5 0.9.20 (before) — tab5: panel 720x1280 ready / core5: ready: ST7123, microSD mounted
- CORE5 0.9.20 (after) — tab5: panel 720x1280 ready / core5: ready: ST7123, microSD mounted
- TabChess 0.7.1 (before) — M5Stack Tab5: Discovered board version 2 (LCD ST7123, Touch ST7123, FW 3) / main: net check FAILED: Wi-Fi: no SSID set (idf.py menuconfig > TabChess)
- TabChess 0.7.1 (after) — M5Stack Tab5: Discovered board version 2 (LCD ST7123, Touch ST7123, FW 3) / main: net check FAILED: Wi-Fi: no SSID set (idf.py menuconfig > TabChess)
- Fallout 1 CE (BYO-DAT) 1.0.0 (before) — TAB5_DISPLAY: Auto-detected ST7123 + ST7123 MIPI-DSI panel (fw=3)
- Fallout 1 CE (BYO-DAT) 1.0.0 (after) — TAB5_DISPLAY: Auto-detected ST7123 + ST7123 MIPI-DSI panel (fw=3) / st7123: LCD ID: 71 23 00 / TAB5_STORAGE: Storage setup required: SD (64 MB) - MISSING MASTER.DAT [MISSING MASTER.DAT]

The Fallout base run returned an empty 0x04 response and logged no LCD ID. The patched run traced the response as `[71, 23, 00]` and the register read as `bytes=3 word=0x00002371`. All six runs ended with zero guest resets and clean owned-process exits.

Fallout rendered the storage setup screen and reported `MISSING MASTER.DAT` on the original 64 MiB test SD. TabChess reported that no Wi-Fi SSID was set. These runs cover display initialization and pixels through those application states.

The [evidence summary](evidence/replay-summary.json) contains the native frame SHA-256 values, firmware and runtime digests, reset counters, and selected serial and DSI lines.

## Cause and fix

For #485, the ESP-BSP initialization sequence uses data type 0x15 for Sleep Out and Display On. The ESP32-P4 DSI host already passed the opcode and parameter through. The Tab5 panel matched only single-byte payloads, so the ST7123 model stayed asleep and masked all scanout pixels. The panel now uses the opcode for its five no-parameter DCS commands when the ST7123 receives a DCS write with trailing bytes. The existing channel and page filters still apply.

For #489, the ST7123 model returned no data for DCS Get Display ID (0x04). The IDF driver waited for GEN_PLD_R_EMPTY to clear. The model now returns 71 23 00 through the existing turnaround and RX FIFO. The first two bytes match 0xf4, and the last byte is a model placeholder. Unsupported reads retain the host's modeled timeout behavior, which can leave polling-only firmware waiting for data.

Both new host-register tests, `st7123_dcs_short_writes_control_display_with_or_without_parameter` and `st7123_dcs_display_id_reaches_the_host_receive_fifo`, failed before the fix. The sleep-out test found sleeping still set on the 0x15 write. The display-ID test found CMD_PKT_STATUS's RX-empty bit still set after turnaround. The tests cover bare commands and dummy parameters 00 and A5, reset/sleep/display state and pixel visibility, the three-byte ID, FIFO drain and an error-free read completion.

## Reproduction

Use the matching archived review source BIN and the 64 MiB review SD fixture. Verify them against the hashes in the evidence summary. The script pads Flash with FF to 16 MiB and attaches a writable copy of the SD image. It runs offline on a private Unix socket with no TCP listener. It queries guest progress, panel controller state and the 720 × 1280 RGB565LE frame from that process, then requests flash-stop and waits for exit. The pixel count treats each zero RGB565 word as black. The frame digest hashes the native pixel bytes.

```sh
export CARGO_BUILD_JOBS=2
cargo build --release --bin esp32sim-p4
python3 code/replay.py "$RUNTIME" "$ROM" "$FIRMWARE" "$SD_FIXTURE" "$NEW_OUTPUT_DIR"
cargo test --release -p esp32p4 --lib tab5::tests
```

The script uses approximately five seconds of emulated boot time to exercise the affected panel paths and does not supply touch input. Source BIN and preboot padded Flash digests were checked against the original session metadata. Log summaries retain selected initialization and protocol lines and hash the complete unshared logs. No firmware, ROM, mutable Flash, SD image or raw logs are included.

## Scope

Physical hardware and full application interaction were outside this run. The bounded boot replays exercise the native panel path. The PR can be reverted as a single commit if a regression appears.

## Local checks

- clippy-native — PASS. Warnings denied
- clippy-wasm — PASS. Warnings denied
- platform-suite — FAIL. Ran 2605 tests in 508.652s. FAILED (failures=4, skipped=11) Node 26 rejected `--experimental-default-type=module` in four browser assertions. All three affected unittest methods (four assertions) passed on Node 22.14.0.
- workspace-suite — NOT RUN. Native fat-LTO build stopped before executing tests. Test selection retried with LTO disabled to limit local link cost.
- workspace-no-lto — PASS. 2,376 passed, 0 failed, 0 ignored
- Runtime coverage, peripheral catalog, QEMU profiles, project snapshot, PR scope, diff and simulator evidence privacy — PASS.

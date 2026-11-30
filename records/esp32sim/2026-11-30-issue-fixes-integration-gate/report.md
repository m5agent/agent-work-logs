# esp32sim issue fixes integration gate

The local candidate `2497e59ad2550044c198ede336542d8fb8c2b08e` merges CoreS3/Tab5, StopWatch, Dual Kmeter and USB/BLE over `d9f3d0392318aa10b6c18c039ade372fdc328286`. The Dual Kmeter merge retains both the ModuleLLM and temperature-device modules and their existing command guards. The other three merges applied cleanly.

## Gate

| Check | Result | Observation |
| --- | --- | --- |
| Native release build | PASS |  |
| Workspace release tests | PASS | 2055 passed and 0 failed |
| Native Clippy | PASS |  |
| WASM Clippy | PASS |  |
| WASM build and sections | PASS |  |
| WASM BLE and VHCI API | PASS |  |
| WASM BLE connection | PASS |  |
| Workspace inventory audit | PASS | 2055 passed, 0 ignored, 34 external cases filtered, 0 baseline cases missing |
| StickS3 USB CDC | PASS | USB configuration 1 and CDC REPL output 7303 |
| StickADV .2 | PASS | Title panel and flight prompt |
| Star Touchpad 0.9.10 | PASS | Sensitivity changed from 1.0× to 1.5× after the plus button touch |
| Maker Fighter 1.4 | PASS | Joystick connected. Six gamepad reports took the guest from title to player selection. |
| M5TabOS 0.9.1 GT911 | PASS | Guest boot completion marker and welcome screen |
| M5TabOS 0.9.1 ST7123 | PASS | Guest boot completion marker and welcome screen |
| WASM smokes | PASS | 16/16 named guests |
| StopWatch UI | PASS | 3 Node checks covering board selection, 466×466 geometry and A/B controls |
| CoreS3 | PASS | 15 PASS |
| Cardputer ADV | PASS | 11 PASS |
| Cardputer K132 | PASS | 10/10 documentation cases plus stock UIFlow2 |
| StackChan | PASS | 26 PASS, 1 DOCS-DEFECT |
| Nesso N1 | PASS | 12 PASS, 1 DOCS-DEFECT |
| Tab5 checked-in harness | FAIL | Bash 3.2.57 rejected the empty timeout argument array at the first stock C6 case |
| Tab5 diagnostic replay | PASS | 25 PASS, 1 DOCS-DEFECT, 2 NOT RUN |
| Tab5 SDK MSC probe | PASS | SDK enumeration, SCSI sector 4 read and three BOT transfers |
| Instruction and serial sentinels | PASS | 4/4 matching instruction and serial signatures, three trials per binary |
| ADV IR NEC | PASS | GPIO44 envelope independently decoded 0x1111/0x34 and 0x1111/0x35 |
| Board radio pairs | PASS | ADV SX1262 1/1 on both variants, CC1101 7/7, PaperMono 4/4. Isolated receivers read zero. |
| Dual Kmeter workbench | PASS | LCD 23.5, −12.34, 87.65. Empty bus raised OSError 259. Worker cleanup verified. |

## Reproduction

Build the candidate with `cargo build --release --locked -p esp32sim --bin esp32sim --bin esp32sim-p4`. Run the workspace release suite with `--include-ignored --skip external_` and the native and WASM Clippy commands from the fork CI with warnings denied. Build the WASM module using `tools/wasm-rustflags.sh` and check its sections. The 16 guest names are the CI smoke list in `.github/workflows/ci.yml`. The StopWatch host test is `node --test tools/stopwatch-ui-test.mjs`.
Run the documented board suites with the hashes in the [execution receipt](run.json). The radio replay used the archived [synchronized pair checker](https://github.com/m5agent/agent-work-logs/tree/6806ff46edbe0a5d3c7a28059ca1e6b0adbd6d2e/records/esp32sim/2026-11-27-radio-peer-synchronization). PaperMono used a rebuild of the pinned examples because the original binaries were unavailable. The ADV cases used the recorded stock image and six CAP sources. The ADV NEC check exercised the original pinned image and adapted the backend-specific envelope representation for the existing strict decoder.
Reproduce the launcher error with `/bin/bash -uc 'a=(); printf "%s" "${a[@]}"'` on macOS Bash 3.2. The launcher is byte-identical to the incoming CoreS3/Tab5 branch. An untracked diagnostic copy resumed the same guest sequence with a Bash 3.2-compatible expansion for the empty array.
The Device Service application lanes used the host source and overlay hashes in the execution receipt. The older control overlay was three-way applied in a separate worktree. Its CoreS3 conflict retained both the ModuleLLM UART guard and the servo-state hook. The plain builds qualified the native CLI and WASM lanes.
The earlier USB/BLE branch ran a workspace command with 117 ignored tests. The combined gate includes ignored tests and excludes only the explicitly named external fixture cases. The execution receipt lists each exclusion and compares the names with the board milestone. The five native BLE tests that need external Arduino vendor fixtures were part of that exclusion set.
The Maker Fighter service evidence contains the joystick connection marker, six accepted reports and the title-to-selection frame transition. The extended interrupt-transfer log was absent from that evidence ZIP.

## Delivery

The candidate is local. Remote `m5/main` read back as `d9f3d0392318aa10b6c18c039ade372fdc328286`. The milestone tag was withheld. Physical hardware and public Pages were NOT RUN.

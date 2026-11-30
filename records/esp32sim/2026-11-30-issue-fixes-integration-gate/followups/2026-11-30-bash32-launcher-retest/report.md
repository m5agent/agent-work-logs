# Bash 3.2 launcher revalidation

The combined runtime is the same as the [four-branch integration run](https://github.com/m5agent/agent-work-logs/blob/3e6f2458457abde107b8995b9e7826d11b73d2cc/records/esp32sim/2026-11-30-issue-fixes-integration-gate/report.md).
Commit `0f6be33364b9f5f91c9940932da2d86119a06748` guards the Tab5 runner's optional timeout arguments.
Running the checked-in suite with `/bin/bash tools/tab5/run_all_tab5.sh` on macOS
Bash 3.2.57 completed all 35 captures. All firmware and ROM hashes match the
original diagnostic run. The SDK probe enumerated and read sector 4 through
full-speed USB MSC, including the command, data and status transfers.

The audit found a second empty-array path in `tools/run-s3b-docs.sh` when a
display fixture has an ELF and the runner has no arguments to pass. On
`0f6be33364b9f5f91c9940932da2d86119a06748`, the Cardputer display fixture reproduced
`flags[*]: unbound variable`. Commit `95c38ee42a52d3523b1e11aae1b9506383a16d39` guards the expansion.
The full K132 suite passed with the matching display ELF present. The other
raw expansions use arrays populated at every current call site.

| Check | Result | Observation |
| --- | --- | --- |
| Native release build | PASS | Previous combined gate on 2497e59a |
| Workspace release tests | PASS | 2055 passed and 0 failed |
| Native Clippy | PASS | Previous combined gate on 2497e59a |
| WASM Clippy | PASS | Previous combined gate on 2497e59a |
| WASM build and sections | PASS | Previous combined gate on 2497e59a |
| WASM BLE and VHCI API | PASS | Previous combined gate on 2497e59a |
| WASM BLE connection | PASS | Previous combined gate on 2497e59a |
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
| Cardputer K132 | PASS | 10/10 documentation cases plus stock UIFlow2 on the final commit, with the optional display ELF present |
| StackChan | PASS | 26 PASS, 1 DOCS-DEFECT |
| Nesso N1 | PASS | 12 PASS, 1 DOCS-DEFECT |
| Tab5 checked-in harness | PASS | 25 PASS, 1 DOCS-DEFECT, 2 NOT RUN across 35 captures on macOS Bash 3.2.57 |
| Tab5 SDK MSC probe | PASS | Full-speed SDK enumeration, sector 4 read and BOT checks in the checked-in suite |
| Instruction and serial sentinels | PASS | 4/4 matching instruction and serial signatures, three trials per binary |
| ADV IR NEC | PASS | GPIO44 envelope independently decoded 0x1111/0x34 and 0x1111/0x35 |
| Board radio pairs | PASS | ADV SX1262 1/1 on both variants, CC1101 7/7, PaperMono 4/4. Isolated receivers read zero. |
| Dual Kmeter workbench | PASS | LCD 23.5, −12.34, 87.65. Empty bus raised OSError 259. Worker cleanup verified. |
| Shell portability | PASS | Both checked-in runners exercised with empty optional arguments under Bash 3.2.57 |

The paths exercised were native virtual devices and the archived WASM runs.
The two Tab5 NOT RUN cases and the known documentation defects retain their
original reasons in the [execution receipt](run.json).

GitHub confirmed both branches and the annotated tag resolve to the candidate. [Milestone](https://github.com/m5agent/esp32sim/tree/m5-milestone-issue-fixes-20261130)

# PaperS3 FastEPD and native semantic inputs

The combined Device Service release uses host merge `7121388fc10e4aac022efce7210886284c435350` and packaged fork `a62c8769c144a402da672682bc4400e95988332b`. The fork gate ran on the same exact commit. The deployment package adds the existing hash-locked service-control overlay. [Full fork gate](https://github.com/m5agent/agent-work-logs/blob/1607cc7525ab2e120e72b5471fbd81a1ed74bd43/records/esp32sim/2026-12-02-fastepd-tagged-full-fork-gate/report.md)

| Gate | Result |
|---|---|
| Workspace release, native Clippy, WASM Clippy | PASS |
| Exact DeskFolio and four instruction sentinels | PASS |
| CoreS3 | 15/15 |
| Cardputer ADV | 11/11 |
| Tab5 | {'PASS': 25, 'DOCS-DEFECT': 1, 'NOT RUN': 2} |
| PaperS3 docs and stock | 10 PASS |
| PaperDIY docs and stock | 7 PASS |
| PaperMono e-paper batch | 23 PASS, 1 FAIL, 1 DOCS-DEFECT, 2 NOT RUN |
| PaperColor e-paper batch | 15 PASS, 2 DOCS-DEFECT |
| StickC Plus2 docs and stock | 11 PASS, 1 DOCS-DEFECT |
| ET047TC1 and Paper board tests | PASS |

Workspace tests used the repository's pinned MicroPython and P4 firmware prerequisites. The first workspace attempt with those assets missing could not run the P4 co-simulation tests. The exact DeskFolio capture was accepted against app content and completed panel refreshes. The application comparison checked rendered content and panel refreshes across both emulator lanes. The tested app shows the same language chooser and Wi-Fi setup page as the QEMU control. The frame bytes differ.

The candidate passed the three original-image checks before cutover. The Cardputer ADV direct Escape probe was accepted with the pinned FeiyuOS image. Guest FIFO and timing evidence from the same lane used the pinned ADV keyboard fixture. [Cardputer ADV input evidence](https://github.com/m5agent/agent-work-logs/blob/05189c645b5f745afab33f5c936a724090b28699/records/m5stack-esp-emulator/2026-12-02-issue-357-native-cardputer-navigation/report.md) Primary and gateway readback verified health, catalog parity, preserved history and browser asset identity. A watcher canary with the runtime omitted used esp32sim and collected its normal evidence. The review Device Service switched after the queue and leases drained. The saved StopWatch startup shadow canary ran on esp32sim and passed boot and UI, observation and device state with zero submission events. The overall live reviewer outcome was SIM_PARTIAL. An additional staged network case passed the Device Service data-plane and isolation checks. The shadow reviewer retained its DNS failure verdict because the app attempted a lookup that failed. The review control process stayed in shadow mode and the managed workers kept their prior launcher identities.

The primary and gateway were cut over at 2026-12-01T18:28:22.755838+00:00 and verified at 2026-12-01T18:28:28.087801+00:00. The review worker changed at 2026-12-01T18:28:30.468262+00:00 after the queue and leases drained, and readback finished at 2026-12-01T18:29:47.741790+00:00. The first primary attempt rolled back at 2026-12-01T18:27:24.938696+00:00 because the watcher harness still expected a removed scratch token file. The successful retry read the configured credential. Review catalog readback restored the known Tab5 QEMU adapter cache from the earlier dual-role release. Each role keeps two prior rollback releases. PaperMono `microsd` retained the pre-existing mismatch against the original seven-band oracle with the reconstructed `PaperMonoTest.jpg` fixture, and the two LoRa rows lacked pinned inputs. Rollback restores the role launchers and verifies the old service health. This run covers virtual devices. Physical hardware and browser guest execution were NOT RUN.

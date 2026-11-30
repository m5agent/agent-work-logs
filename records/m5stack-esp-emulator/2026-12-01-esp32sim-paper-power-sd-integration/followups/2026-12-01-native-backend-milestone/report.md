# esp32sim backend milestone and native qualification

The fork fast-forwarded to `4f6d17deff0c635f9b07bdc2c718221bcde8a0d9` after merging the board gaps, SPI SD registers and CoreS3 QRCode branches in that order. The final change adds a timed Paper PM1 input. The published tag is `m5-milestone-backend-complete-20261201`. The service source integration merged as `1adf251d00c8385727f248b84b3f14b75baaa596`. [Fork tag](https://github.com/m5agent/esp32sim/tree/m5-milestone-backend-complete-20261201) · [Service PR #316](https://github.com/m5agent/m5stack-esp-emulator/pull/316)

| Gate | Virtual-device or automated result |
| --- | --- |
| Workspace release tests | 2,067 pass |
| Native and WASM Clippy | Pass with warnings denied |
| WASM build and sections | Pass |
| Boot sentinels | Five match baseline serial hashes and instruction counts |
| CoreS3, ADV, K132 | 15/15, 11/11, 11/11 |
| Tab5 | 25 pass, one documentation defect, two sketches absent |
| Device batches | Five Atom S3 boards, Basic v2.7 and StackChan meet their expected results. StickS3 PM1 and wakeup examples and StopWatch `m5pm1_m5ioe1-6` retain the S3-B documentation defects. |
| Radio and C6 | Nine radio lanes pass and four C6 routes match baseline against the same pinned rebuilt fixtures |
| Seeded SD | CoreS3, Cardputer and ADV checks pass |
| QRCode | Four CoreS3 module cases pass, empty-bus control is quiet |
| Paper PM1 key | Original UIFlow2 guest event passes on both boards in native and WASM |
| PaperColor SPI SD | Reversible 512-byte read/write/readback/restore and absent-card control pass in native and WASM |
| Saved issue replays | 15 pass, including the exact StopWatch Demo Plus portable firmware |
| Service platform and repository checks | 2,605 tests, 11 skips. All validators, PR scope, whitespace and four GitHub checks pass. |

Firmware and runtime identities for the existing Paper controls and all 15 replays are in the [companion report](../../report.md).

## PaperColor fixture correction

The release tag retains the four failures observed in the original batch. A matched replay at the S3-D milestone `5f795a9b`, the midpoint `16a0222d`, baseline `447a0dcb`, and combined `4f6d17de` passed all four cases. The original batch used a 733 Hz WAV where the checker expects 700 Hz, a generic SD card without two expected PaperColor PNGs, and omitted the matching ELFs needed by the wake checker. Each runtime successfully cold-booted at about 45 seconds. With tracing enabled, each reports a second guest `setup()` call on both PM1 firmware cases. The no-input trials do not reset. The microphone guest reproduces 700 Hz and 1,200 Hz. The microSD guest displays both expected filenames on distinct completed frames. The absent-card control reports `SD card not inserted.`

Use `tools/run-paper-docs.py papercolor` and `tools/check-paper-docs.py` on the four targeted cases. Stage the archive's `migration.ino.merged.bin` and `migration.ino.elf` as `sketch.merged.bin` and `sketch.elf` in each case directory. Let the runner inject its built-in tones. Supply a 64 MiB FAT32 card with distinct PNGs named `picture_01.png` and `picture_02.png`. The replay uses the firmware archive's pinned rebuilds. The older individual binary hashes recorded for S3-D differ. [Firmware archive](https://github.com/m5agent/m5stack-firmware-archive/tree/main/devices/papercolor/arduino-docs) · [Fixture and guest event evidence](evidence/papercolor-fixture-recheck.json)

## Reviewer comparison

Both shadow runs of the Tab5 playback tap were partial on esp32sim. One of two QEMU runs verified the same frame region. In the first esp32sim run, the controller acknowledged one of two reports on the second tap. In the second run, it acknowledged both and the expected region timed out. The first tap already matched a one-pixel shifted region. The global reviewer flag stays off. The Cardputer dictionary pronunciation jobs encountered Linux namespace admission on both shadow lanes, so the semantic pronunciation verdict remains unverified there. Other replay cases retain their individual verdicts in the comparison. Submissions were disabled.

The exact managed #238 snapshot passed its setup and used the resident worker scope. Its `generic-observe` QEMU Wi-Fi evidence was `SIM_PARTIAL / E_NETWORK_PARTIAL`. The separately run portable guest reached `Got IP`. Issue #238 stays open.

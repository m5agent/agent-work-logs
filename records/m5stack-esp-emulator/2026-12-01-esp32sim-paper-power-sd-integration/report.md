# Paper power-key and SPI SD integration

The integration candidate `4f6d17deff0c635f9b07bdc2c718221bcde8a0d9` carries the three ordered
fork merges and a PaperMono/PaperColor PM1 power-key change. The browser sent a
timed `pwrkey` command. PaperSpi now accepts that command and the existing
no-argument form. The model holds the PM1 live bit until its virtual-time
release deadline. Register 0x48 retains the event bit until the guest reads it.
The unit test verifies both bits through the I²C device attachment. The default
pulse is 200 ms and overlapping or invalid presses are rejected.
[M5PM1 datasheet](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1207/M5PM1_Datasheet_CN.pdf)

| Case | Virtual-device result |
| --- | --- |
| Native PaperMono and PaperColor PM1 | PASS. Device Service accepted the normal power tap. Each UIFlow2 guest reported its BtnPWR event and each lease stopped. |
| Browser PaperMono and PaperColor PM1 | PASS. Original UIFlow2 button observer recorded a fresh event followed by a released heartbeat. Each Worker was gone after Stop. |
| Native PaperColor SD | PASS. A seeded original initialization read block 100, wrote and read a distinct 512-byte pattern, restored the original and read it back. The unseeded control rejected its first read. |
| Browser PaperColor SD | PASS. Same 512-byte seeded diagnostic and a fresh Worker with no attached seed. The unseeded guest returned false on its first read. |
| Browser PaperMono SDMMC | PASS on the seeded regression control. |

PaperColor routes CS on GPIO47, SCK on GPIO15, MOSI on GPIO13 and MISO on
GPIO14. The combined candidate includes the SPI SD status and configuration
register changes. The exact browser sequence and the native probe passed
before any extra board changes. The native probe also read PM1 GPIO registers
and exercised the configured rail as a diagnostic. An extra SPI or card-detect
patch was unnecessary. Attribution to an individual fork change remains unverified.
[Official PaperColor pin map](https://docs.m5stack.com/en/core/PaperColor#pinmap)
[Earlier seeded comparison](https://github.com/m5agent/agent-work-logs/blob/6abfd09f97aad14280c7189917889781ead552c1/records/m5stack-esp-emulator/2026-11-30-browser-round2-release-gate/followups/2026-11-30-paper-browser-defaults/report.md)

Build the candidate with Rust 1.100.1. Use the repository's
`cargo test --release -p esp32s3 --lib pmic_power_key_tracks_duration`
and `tools/wasm-build.sh` entry points. For the browser replay, stage a
matching runtime manifest and use the original PM1 observer and seeded
PaperColor diagnostic linked above. For Device Service, attach the hashed seed
through an ordinary session and run the UIFlow2 `machine.SDCard` block API on
the documented pins. Collect same-session evidence before stopping and verify
the stopped result. The [receipt](evidence/paper-and-issues.summary.json)
binds the firmware, seed, native binary and WASM hashes and includes 15
same-session firmware issue replays. Session identifiers, local filesystem
paths and raw receipts are excluded. Browser and native guest evidence
remain separately identified.

Hardware validation and resident deployment were outside this record.

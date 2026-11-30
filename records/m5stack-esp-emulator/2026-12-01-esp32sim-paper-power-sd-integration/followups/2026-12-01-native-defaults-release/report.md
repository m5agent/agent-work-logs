# Native Device Service defaults and scoped reviewer startup

The six model defaults merged in [PR #317](https://github.com/m5agent/m5stack-esp-emulator/pull/317). The source tree at `b67327f3bcd48d0d833eea38dc97840006a09a56` matches tested PR head `38897533e95dd9989bf6544364d2956676c4041d`. The pinned native fork is `4f6d17deff0c635f9b07bdc2c718221bcde8a0d9`. Python 3.12 passed 2,605 tests with 11 skips. All four validators, PR scope, whitespace, and four GitHub checks passed.

| Device | Ordinary Device Service default | Evidence or open gate |
| --- | --- | --- |
| Atom EchoS3R | esp32sim | Guest A press/release, legacy startup with PCM, and verified startup review |
| AtomS3U | esp32sim | Guest A press/release, matched paired RGB fixture, and verified startup review |
| AtomS3R-CAM | esp32sim | Matched five distinct camera captures; reviewer HTTP video remains partial |
| AtomS3R-M12 | esp32sim | Matched five distinct camera captures; reviewer HTTP video remains partial |
| AtomS3 Lite | esp32sim | Corrected Arduino serial fixture verifies press/release and startup review; original remains a negative control |
| Basic v2.7 | esp32sim | Display and paired I²C/IP5306/button replay, including two plain sessions with no variant override |
| PaperColor | QEMU | Combined Wi-Fi/BLE firmware remains white on the native framebuffer; standalone SPI SD, PM1 and corrected Arduino cases pass |
| StackChan | QEMU | Full paired legacy fixture still lacks its expected combined magnetometer/power and peripheral verdict |
| StickS3 | QEMU | Provisioning/cloud-assistant application step is partial |
| StopWatch | QEMU | Full paired PM1 finish marker is absent on esp32sim; exact managed STA review remains partial |
| Tab5 | QEMU with existing per-firmware esp32sim selection | Second Music Test tap misses its reviewer playback-region assertion |

All 12 staged sessions with runtime omitted selected the new defaults. They returned serial, device-state and events, QOM and Flash snapshots and diffs, verifiable evidence ZIPs and stopped history. The four gateway canaries exercised the same route with AtomS3U and Basic v2.7. Explicit QEMU and the prior firmware-specific Tab5 selections remain available. [Watcher receipts](evidence/ordinary-defaults.json)

## Reviewer scope

The installed reviewer enables its device/job map for `startup` on the five Atom S3 devices only. Two source-level shadow runs of each route used the normal selector and matched or exceeded the QEMU verdict level. EchoS3R, AtomS3U, and the corrected Lite returned `SIM_VERIFIED`. CAM and M12 returned `SIM_PARTIAL / E_NETWORK_PARTIAL`, with camera initialization established and HTTP video unverified. Unmapped Tab5 and PaperColor jobs selected their QEMU paths in both trials. Job-type routing checks also kept explicit inputs, Unit fixtures, and network claims on their previous paths. No review requested submission.

The native EchoS3R and QEMU PaperColor saved-review smokes reached `SIM_VERIFIED` with zero submission requests on their sequential retries. The original parallel run recorded a native control handshake failure and a QEMU flash transfer failure. Both outcomes remain in the receipt.

Tab5 sends the same 720×1280 frame geometry on both engines. The first native tap matched the expected crop within the reviewer's existing one-pixel tolerance. The second tap had one incomplete controller receipt and one expected-region timeout. The optional 300 ms tap experiment passed once and was partial once. The evidence supports retaining the existing Tab5 route without a production crop or timing adjustment. [Reviewer receipts](evidence/scoped-reviewer.json)

## StopWatch saved review

Issue [#238](https://github.com/m5agent/m5stack-esp-emulator/issues/238) remains open. The exact saved job ran with the resident managed worker's existing `stopwatch_preconfigured_sta` admission. The configured setup completed and the capture contained one complete DHCP exchange. The saved review retained `SIM_PARTIAL / E_NETWORK_PARTIAL` with submission disabled. The independent portable guest at the same firmware SHA reached `Got IP`. [Managed receipt](evidence/managed-stopwatch.json)

These are virtual-device results. The runs did not measure physical hardware behavior.

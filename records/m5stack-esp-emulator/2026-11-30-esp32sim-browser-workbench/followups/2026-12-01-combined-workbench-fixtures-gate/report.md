# CoreS3 browser example fixtures on the combined esp32sim backend

## Virtual-device validation

The combined fork candidate `b4f231005cf48d8d3d539929f711ff04c3bb4c8b`
is based on the published backend milestone
`4f6d17deff0c635f9b07bdc2c718221bcde8a0d9`. The host replay uses
`a1178781ef4b05d05616689a1681b700400cae11` and a source-built esp32sim
WebAssembly file with SHA-256
`300bff3079358e01015cbec5233c710b178eeb9c4367b0843bc25ffd689d9227`.
The browser replay used the asset manifest SHA-256
`926ed016be0ffac9041e8a72748bf86315a504178f220a2cd07a7d3e0e1c6747`.

Chromium ran the 17 unmodified UIFlow2 examples from the official
[`a61a2940` source tree](https://github.com/m5stack/uiflow-micropython/tree/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6).
The UIFlow2 v2.5.3 programming image SHA-256 was
`b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.
The Workbench verified source size and hash before UART REPL submission.

| Group | Original cases | Positive and negative controls |
| --- | ---: | --- |
| QRCode Module | 4 | Payload shown in all four scan modes. Scanner power, trigger timing, UART bytes and missing I²C expander checked. |
| FACES Module | 3 | Calculator 9, keyboard K, and gamepad Up/Down press and release shown after their actual I²C reads. Empty bus and incorrect module ID rejected. |
| ENV III and ENV Pro | 2 | The ENV III chart changed after injected sensor samples. The ENV Pro thermometer moved from about 25.5 °C to 37.5 °C. Detached originals reported missing devices. |
| Modbus RTU | 2 | Master completed eight request/reply pairs. The original slave displayed register 1000 at 258, accepted a write of 4660 and returned 4660. The detached master reported its timeout path and the detached slave had no reply transport. |
| WLAN AP, TCP Client and MQTT Client | 3 | Guest AP status displayed associated and detached states. TCP client displayed three replies. MQTT displayed the initial restricted-peer publication, and an actual touch sent the original guest payload. The next frame showed the updated reply in the guest subscription field. A direct socket outside the declared fixture was refused. |
| TCP Server | 1 | Two TCP messages from the confined browser peer reached the guest LCD and were echoed. A detached attempt did not change the guest screen. |
| USB HID | 2 | The virtual host enumerated the guest. USB endpoint 0x83 carried the CardKB `a` keyboard report and the touch-generated mouse report. Idle and detach cases left no report, and the missing CardKB was detected by the original. |

The separate CoreS3 original Arduino RTC firmware
`cf450835c9b8d88f815272158040afee79f0d88cf32b1f46add9bd783b8ab00d`
used the unchanged placeholder Wi-Fi settings. The controlled SNTP server
returned a fixed UTC epoch; guest RTC and ESP32 UTC advanced together and
the UTC+8 line crossed the day boundary. The detached firmware remained on
`WiFi Connecting...`. This Arduino firmware is outside the 208-entry
UIFlow2 matrix. Each browser case released its Worker.

Two standalone ENV originals separately stopped at their missing `I2C`
import on UIFlow2 v2.5.3. The ENV presets use the two original M5UI examples
above. The standalone paths and error lines are recorded in the
[ENV virtual-device report](https://github.com/m5agent/agent-work-logs/blob/c09dcf92b3558e6b3200b12155b56b3fa18aeb54/records/m5stack-esp-emulator/2026-11-30-esp32sim-browser-workbench/followups/2026-11-30-env-oracles-batch/report.md).

The ADV CC1101, LoRa1262 and LoRa868 CAP pairs were also replayed on the
same browser export. Each receiver heard no packet before pairing, then
showed the intended guest payload after pairing. The radio fixture covers
modeled controller traffic.

## Native regression

The workspace passed 2,069 release tests and the native and WASM lint
lanes. The four sentinels matched baseline serial hashes and instruction
counts across three trials. CoreS3 completed 15/15 and Cardputer-ADV 11/11,
including their SD checks. The ADV harness and checker are tracked in the
[firmware archive](https://github.com/m5agent/m5stack-firmware-archive/tree/9803a2ebb182082470cf9bc8485822e93bfd5a8e/tools).
A fresh isolated copy of the seven official ROMs was verified by the
fork's pinned fetch script. The five common ROMs also matched the release
manifest. The [result summary](evidence.summary.json) identifies the exact
release binaries used for the native cases.

The first Tab5 WLAN run stopped because its C6 artifacts were missing.
The exact four original ESP-Hosted 2.0.13 boot files were recovered and
verified against the prior Tab5 gate. The historical ELF was used for the
`bb_init` symbol in the runner. The retained reference ELF identifies
`bb_init` at `0x4208084c`. All 252 bytes match at exactly one mapped
address in the original app, whose SHA-256 is
`09e9c2db28e5bd0d32a6f0985df994c4a8b4215d1450043f97a92d2685f383bb`.
The full block SHA-256 is
`9784600c071bba06ad1222336345b0fdc1ff42a33791b278e857894884576d19`.
The reconstruction selected the existing stub with the equivalent
`stub=0x4208084c=0` CLI form and booted the original binaries. The complete exact-image Tab5 gate passed 25 checks. One known speaker
source defect and two unavailable original docs cases retain their
published classifications. The missing-input attempt is recorded above.

## Reproduction

Build from the fork commit with
`platform/tools/bootstrap_browser_runtime.py --source-checkout <fork>`.
Export the host with that runtime and the admitted CoreS3 programming
image. For each named preset, start a session, use the official example
loader, select Run and perform the listed inputs. Capture the guest canvas
and use the state queries documented in the fork control protocol. Use a
fresh plain CoreS3 session for the detached controls. For Arduino RTC,
load the exact firmware image and check both the configured and detached
profiles. The [result summary](evidence.summary.json) records original
source hashes, input observations, guest frame hashes and cleanup.

# esp32sim reviewer job parity

The comparison reused the saved firmware and input plans from the earlier
qualification. Each selected job was attempted twice per backend through a
shadow reviewer calling a private Device Service. The application sessions
used explicit runtime selection. The fixed SoftAP comparison used the
`qemu-wifi` fixed fixture. Replays ran with submission disabled.
[Earlier qualification](https://github.com/m5agent/agent-work-logs/blob/1559b2d3c3c88000765a844b0b4faca8f506d9c7/records/m5stack-esp-emulator/2026-11-30-esp32sim-final-device-defaults/evidence/qualification.summary.json)

| Job | QEMU | esp32sim before | esp32sim after | Remaining condition |
| --- | --- | --- | --- | --- |
| Device-input assertion | SIM_PARTIAL | SIM_PARTIAL, double-click and chord rejected | SIM_PARTIAL, both actions delivered and frame changed | Application-specific state assertions are missing. |
| Dial encoder | SIM_PARTIAL | SIM_PARTIAL | SIM_PARTIAL | Both services deliver +3 detents and the frame changes. The reviewer also interprets the encoder name as a keyboard probe, which remains unconfirmed. |
| Dictionary pronunciation | Guest NOT RUN | Rebuilt storage seed rejected | v2 accepted, guest NOT RUN | The private worker lacks namespace admission. esp32sim has no equivalent to the pinned isolated HTTPS lane. |
| Fixed SoftAP | SIM_PARTIAL, local network PASS | Profile rejected at admission | SIM_PARTIAL, local network PASS | The network probe produces no display frame. |
| Crash control | SIM_PARTIAL, E_SIM_APP_CRASH | SIM_PARTIAL, E_NO_FRAME | SIM_PARTIAL, E_SIM_APP_CRASH | The intentional abort halts the firmware. The reset report is the initial power-on reset. |
| Filesystem output | SIM_PARTIAL, SPIFFS PASS | SIM_PARTIAL, SPIFFS PASS | SIM_PARTIAL, SPIFFS PASS | Both read the expected stopped-session file before the display readiness gate returns E_NO_FRAME. |
| SD write | SIM_PARTIAL, retained FAT output present | SIM_PARTIAL, SD mount timed out | SIM_PARTIAL, retained FAT output present | Both headless probes write on boot. The requested key-triggered write remains unverified. |

The Device Service sends StopWatch double-click and A+B chord edges through the
board GPIO mappings. The fixed SoftAP profile admits only Cardputer ADV on
esp32sim and reuses the isolated station and existing DHCP/ARP/HTTP peer. The
reviewer checks that the retained ZIP runtime and capture hash match the
session, and the peer supplied a fixed response with zero host IP backends.

In the esp32sim Core2 crash fixture, concurrent UART writes damaged the raw
abort opening. The service recovered core 1 and call site `0x400d77dc` from a
SHA-256-checked UART dump with matching ELF prefix and intact five-frame
backtrace. The preserved reset report was `POWERON_RESET`. The reviewer
labeled the matched receipt `guest_failure_observed`; attribution of genuine
firmware crashes to a firmware defect still requires independent evidence.

In the Cardputer ADV SD probe, the original ESP-IDF SPI driver requested SCR
during initialization. The fork now sends the native card register data via
ACMD51 and returns the R2 response plus the SD Status register via ACMD13.
The after-run checked the guest remount marker and the stopped FAT inventory
against the same seed and `/PROOF.BIN` digest.

## Rebuild the pronunciation v2 seed

Install the pinned [dependencies](code/requirements.txt) under Python 3.12,
then use `sd_image.py` from the Device Service source.

```sh
python3 -m pip install -r code/requirements.txt
PYTHONPATH="$DEVICE_SERVICE_SOURCE/platform/tools" python3 code/build_pronunciation_seed.py pronunciation-v2.img
```

The recipe makes a 64 MiB FAT32 image with one StarDict `hello` entry and an
empty audio cache. Two builds produced
`6b412922ae6359ea88126b5e6d26d34d25c5e003bc5a189c1e869bbc581a482a`.
The prior v1 seed remains pinned. The versions bind both the upload artifact
and the stopped FAT evidence. In the shadow HTTP API, presenting v2 bytes with
the v1 selection returned 400, and explicitly selecting v2 returned 202. The
v2 job then stopped at Linux namespace admission.

## Reproduce the comparison

Bootstrap the native binaries using the stated fork and Device Service control
patch, start private services with separate state and a flag-on shadow, and
clone the saved jobs with submission disabled. Use the firmware and seed
digests in the [receipt](evidence/jobs.summary.json). Request evidence through
the same lease and stop with history retained. For SPIFFS, retain Flash long
enough to read the partition and release it after inspection. For SD, read
`/api/v1/sessions/{id}/storage/sd` after stop and match the file SHA-256.

The evidence summary retains firmware, runtime, capture and output hashes,
action and assertion results, reset reason, and cleanup state. Raw service
records are excluded. Browser-WASM guest, hardware, resident rollout and
Burner submission are outside this execution.

## Regression and delivery

CoreS3 passed 15/15 and Cardputer ADV passed 11/11 using the archived
firmware bytes. Tab5 passed 25 cases. Two documentation entries had no
runnable sketch, and the original speaker example retained its documented
build defect. The corrected speaker fixture passed. Five boot sentinels
matched their baseline receipts. The fork release workspace suite passed
2,062 tests, and native and WASM Clippy passed. The local optimized release
binaries and workspace test build used eight codegen units with LTO disabled.

The platform check covered 2,605 cases, with 11 skips. Three standalone
host test invocations timed out in the concurrent run and passed on targeted
retry. The combined reviewer staging suite passed 377 tests. A separate
[combined-overlay smoke receipt](evidence/overlay.summary.json) binds the
input, crash and fixed SoftAP paths to the composed reviewer patches and
the new fork runtime.

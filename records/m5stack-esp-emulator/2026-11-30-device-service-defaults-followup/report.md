# Device Service esp32sim default qualification follow-up

Status is PARTIAL. All functional results are virtual-device validation. The [November 28 qualification](https://github.com/m5agent/agent-work-logs/blob/95c7a65b3665d7165b5c018fc6ee003e3f8fb65c/records/m5stack-esp-emulator/2026-11-28-device-service-defaults-qualification/report.md) supplies historical runs where noted. Fresh comparisons used the same registered firmware and two independent leases where reported.

| Board | Shared oracle | Paired fixture | Watcher | Reviewer | Candidate default |
| --- | --- | --- | --- | --- | --- |
| Atom EchoS3R | Matched probe replayed | Native 2/2, QEMU 1 PASS plus 1 flash timeout | Native frame unavailable, QEMU placeholder returned | Saved mapping open | QEMU |
| AtomS3 | 2/2 each | MPU6886 vector 2/2 each, UART guest state retained | 2/2 each | SIM_VERIFIED each | esp32sim |
| AtomS3 Lite | Matched probe replayed | 2/2 each | Native frame unavailable, QEMU placeholder returned | Saved mapping open | QEMU |
| AtomS3U | Matched probe replayed | RGB guest marker 2/2 each | Serial-only endpoints 2/2 each, RMT detail open | Saved mapping open | QEMU |
| AtomS3R | Historical native 2/2, QEMU 0/2 | Native raw registers 2/2, legacy synthetic contract retained | 2/2 each | Native verified, QEMU partial | esp32sim |
| AtomS3R-CAM / M12 | Matched camera probe replayed | Original multigeometry, five frames 2/2 per board and runtime | Native watcher frame unavailable | Saved mapping open | QEMU |
| Basic v2.7 | Matched probe replayed | Native boost and voltage request 2/2. Charging expectation differs with no cell | No new pass claim | Saved mapping open | QEMU |
| NanoC6 | 2/2 each | Same UIFlow2 2/2 each | 2/2 each, display unavailable on both | SIM_PARTIAL each | esp32sim |
| Nesso N1 | 2/2 each | Same UIFlow2 2/2 each | 2/2 each | SIM_VERIFIED each | esp32sim |
| PaperColor | Historical shared oracle | Original fixture 2/2 each historically | Historical 2/2 each | Display verified, named legacy network open | QEMU |
| PaperDIY | Native 2/2, QEMU 0/2 | Native 2/2, QEMU 1/2 with a missed A marker | 2/2 each | Display verified and SD-write partial on both | esp32sim |
| PaperMono | Historical shared oracle pass | Historical board and SDMMC 2/2 each, recovered seed passes standalone read | Historical 2/2 each | SIM_VERIFIED each | esp32sim |
| PaperS3 | Native display 2/2 | 2/2 each | Native 2/2, QEMU 1 PASS plus 1 start error | SIM_VERIFIED each | esp32sim |
| StackChan | Existing shared workload | Native NEC 2/2. Magnetometer and power open | Common endpoints sampled | Full parity open | QEMU |
| StamPLC | Native 2/2, earlier QEMU 0/2 | Original LM75 guest and frame 2/2 each after repair | 2/2 each | SIM_VERIFIED each | esp32sim |
| StickC | Matched classic firmware | MPU6886 vector 2/2 each | 2/2 each | SIM_VERIFIED each | esp32sim |
| StickC Plus | Matched classic firmware | MPU6886 vector 2/2 each | 2/2 each | SIM_VERIFIED each | esp32sim |
| StickC Plus2 | Matched classic firmware | Original RTC/IMU 2/2 each, UART guest state retained | 2/2 each | SIM_VERIFIED each | esp32sim |
| StickS3 | Historical matched workload | Original audio capture 2/2 each | Historical 2/2 each | Managed provisioning open | QEMU |
| StopWatch | Historical matched workload | Original PM1 injection 2/2 each | Historical 2/2 each | Managed STA open | QEMU |
| Tab5 | Native 8/8 across panels, legacy 4/4 and 0/4 | Original stereo and touch transport at separate scope | Qualified firmware and panel pairs retained | Music Test saved frame partial on native | Firmware-specific esp32sim, otherwise esp-emu |

## Reproduction and observations

Run the Device Service on an isolated port and state directory. Register each same-image input with `POST /api/v1/firmware`. Create a lease on each runtime with `POST /api/v1/sessions` and wait for the UIFlow2 marker cited by its case in `tests/uiflow2/device_matrix.json` or `tests/uiflow2/run_peripheral_matrix.py`. Drive the original input and QOM sequence. Collect fresh frames, serial, device state, QOM and Flash snapshots and diffs. Export the evidence ZIP and check each member against its manifest. Stop with `purge=0` and verify the retained Flash digest where requested by the watcher case. [Oracle receipts](evidence/stock-probe-summary.json) · [Paired receipts](evidence/pair-original-summary.json) · [Watcher receipts](evidence/watcher-compat-summary.json)

StamPLC routes cycle-zero `temperature-c` through the actual LM75 model. The exact guest fixture acknowledged 37.5 °C and painted its original green marker. Both native StackChan NEC trials delivered address 86 and command 163 through modeled GPIO10. [LM75 receipts](evidence/pair-repair-summary.json) · [NEC receipts](evidence/pair-ir-summary.json)

AtomS3R's BMM150 uses signed 13-bit X/Y, signed 15-bit Z, RHALL, data-ready and trim fields. The legacy QEMU fixture pre-scales raw counts for M5Unified's fixed conversion. The stock driver reports `(-293.88, -197.92, -383.84)` on native and `(-29.99, -19.49, -89.96)` on the legacy synthetic convention. Each lane uses its own expectation. [Register-semantics receipts](evidence/pair-mag-summary.json) · [Bosch BMM150 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmm150-ds001.pdf)

PaperMono's standalone harness recovered the original FAT image `30e8fcb56ada9282944d404fd6929a2f8a2cd112a7b795b8cecd68747507fcea`. The rebuilt documentation firmware `b82ea1880dd233ed5678c1a2ab7abbda7d5b61fff685dad9dac3d749cc68276b` reached 117 SDMMC commands and 23,248 bytes read. The no-card control reached 10 commands and zero bytes read. The original Device Service fixture is the guest read/write check. The rebuilt standalone IMU documentation image fails its historical framebuffer assertion with byte-identical frames on the integration baseline and final fork. This is a known independent documentation-fixture failure. [Standalone receipts](evidence/papermono-sd-standalone-summary.json) · [Batch receipts](evidence/papermono-standalone-full-summary.json)

## Reviewer jobs

| Job | esp32sim | Legacy or remaining gate |
| --- | --- | --- |
| Core2 2048 | SIM_VERIFIED twice; staged run SIM_PARTIAL on board transition | Matching QEMU verdicts on all runs |
| Tab5 UserDemo frame | SIM_PARTIAL on the saved Music Test touch | Legacy verifies. Aligned direct crops differ by one vertical pixel |
| Tab5 UserDemo speaker | SIM_PARTIAL in saved replay | Legacy comparison also partial on its captured action |
| Filesystem output | Guest SPIFFS proof passes, whole job SIM_PARTIAL / E_NO_FRAME | Exact /PROOF.TXT digest recovered |
| Generic audio | Native lease ran, action-correlated PCM unverified | Playback criteria remain open |
| SoftAP | Forced native lease SIM_PARTIAL | Fixed HTTP peer identity and transport open |
| Network/STA | Offline job admitted | Managed STA NOT RUN |
| StickS3 provisioning | Paired speaker path passes separately | Managed provisioning prerequisite unavailable |
| CardputerDict | SIM_PARTIAL / E_CARDPUTER_PRONUNCIATION_ENVIRONMENT | Trusted pronunciation environment unavailable |
| Cardputer SD read | SIM_VERIFIED on prior saved replay | QEMU SIM_VERIFIED |
| Dial encoder | SIM_PARTIAL on the historical paired job | QEMU SIM_PARTIAL |
| CoreS3 joystick Unit | SIM_VERIFIED on prior saved replay | QEMU SIM_VERIFIED |
| Crash | SIM_PARTIAL / E_NO_FRAME on the historical native run | QEMU SIM_PARTIAL / E_SIM_APP_CRASH |
| SD write | SIM_PARTIAL on PaperDIY | QEMU SIM_PARTIAL |
| Saved display jobs | See device table | Same-image receipts retained per device |

For Core2 2048 the original app SHA is `41db3680f167565dc3ba06e30493e5bb9d6985ee2c5c9e7706940d003a1fdcaa` and the vendor boot context SHA is `bfaa9203100a802de6a762217debc3cce269844e2caca7730155cd9bc02bf2d7`. The reviewer composes `cd13c9bc7594ea3ad1994b1192d7bdd620ab1e6fa2adb2abf23152ebd80020d8`, reads the board from two stable captures, then evaluates the four directions using its original board-transition checker. Native selection requires the exact firmware pair and drag capability. [Core2 reviewer receipts](evidence/reviewer-core2-2048-summary.json)

The direct Tab5 UserDemo Music Test crops match pixel-for-pixel after a one-pixel vertical translation. The opt-in matcher checks the exact digest within that bound. The saved review saw both controller acknowledgments but did not advance to the Music Test crop. The resident runtime map stays off. [Tab5 reviewer receipts](evidence/reviewer-tab5-after-observation-summary.json)

## Release

PR [#295](https://github.com/m5agent/m5stack-esp-emulator/pull/295) merged as `07171370aeaf49c2e96bf12b666a7a626830cf13`. Python 3.12 ran 2,596 tests with nine skipped. The five contract and generation validators, PR history scope and whitespace checks passed. GitHub reported both checks successful and no unresolved review threads.

The integrated fork is `4cbb3e94091442386cea09aa2f1287725c1b995e`, tag `m5-milestone-defaults-browser-20261130`. The native service and P4 binary digests are `673596025195acd3be5ce92fa6d432817298a9f4ead3c290c20b776a5fe817cb` and `5010d7a39ba25306fbea7443ced7a0dfa73f968584bc84d93d30fadf0cfefc1f`. The standalone Tab5 harness yielded 25 PASS, one DOCS-DEFECT and two NOT RUN on `f8801a9fbbd645063f1532203de1210a1e98222a`. Its receipt SHA-256 is `6ae7f404f9f92f7508eabe4fbd5821be81932a8f29465f2aadd7b68f281a6ba8`. The integrated review rerun returned SIM_PARTIAL for both Tab5 jobs on each backend. [Fork report](https://github.com/m5agent/agent-work-logs/blob/a2a90e6d34508add493c68f42b0240ed31cd9061/records/esp32sim/2026-11-30-defaults-browser-integration/report.md) · [Integrated Tab5 jobs](evidence/reviewer-tab5-integrated-summary.json)

The exact merged rollout passed 22 isolated ordinary leases, two on each of the eleven boards. The staged flag-off StickC Plus2 saved reviewer job was SIM_VERIFIED and retained the QEMU route. Two earlier Core2 2048 comparisons each verified all four directions on both runtimes. The final staged comparison returned SIM_PARTIAL on both because the legal board transition assertion did not match. [Staged watcher receipts](evidence/watcher-staged-rollout-summary.json) · [Staged Core2 reviewer receipts](evidence/reviewer-core2-2048-staged-summary.json)

The primary and gateway completed cutover at `2026-11-30T02:42:26.824371+00:00`. The first attempt restored both previous launchers after a gateway bootstrap error. The retry waited for launchd to unload the old job and release its listener before installing the gateway configuration. Both staged and resident runs verified the same browser manifest. The gateway watcher then passed for StickC Plus2 and NanoC6 and stopped both leases. The reviewer Device Service cut over at `2026-11-30T02:43:05.047679+00:00` after its jobs and leases drained. The actual resident saved-snapshot replay returned SIM_VERIFIED on QEMU with submission disabled. Its runtime-map flag read back as OFF.

The staged rollback restores the previous reviewer worker first, then the primary and gateway. The prior rollout is `6f138dc9c49e61ac6e6e6af72f4fd3047a2d1005-esp32sim-service-defaults-20261127`. The installed rollback commands are retained with the release and the script digests are in the deployment receipt. [Deployment receipt](evidence/deployment-summary.json)

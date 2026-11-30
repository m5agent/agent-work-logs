# Native Device Service StackChan servo milestone

The [fork tag](https://github.com/m5agent/esp32sim/tree/m5-milestone-stackchan-servo-20261130) resolves to `7993285e7b82884b1d3f1bc75da2ff2962bc743f`. The Device Service patch applied cleanly. The native bootstrap built the published tag and compared its resolved commit with the lock. This record uses virtual-device validation. Hardware validation is NOT RUN.

## Behavior and default selection

The controlled Device Service comparison used fresh leases, registered merged images, typed input, serial and controller readback, and evidence export before stop. Two AtomS3U runs on each runtime produced the same GPIO41 press/release markers and RMT channel 0 counters. The Atom EchoS3R native codec fixture returned 43,128 nonzero samples in each trial. The headless Atom variants and the two cameras reached `E_NO_SIM_PROFILE` in the saved reviewer before scheduling. Both Tab5 Music Test frame reviews verified and both speaker reviews were partial. The same four-channel UserDemo microphone artifact was accepted in two legacy leases and rejected by esp32sim with `invalid_audio_fixture`. The native runtime rejects the legacy PaperColor network profile, StickS3 provisioner and StopWatch managed STA path.

The prior StackChan peripheral fixture still requires its original magnetometer and power telemetry assertions. The servo change has direct eight-pose evidence. The existing Basic v2.7 case expects charge state when the battery is absent. See the [earlier default comparison](https://github.com/m5agent/agent-work-logs/blob/73487ec9db357488a828765a87ad71e1b45a9c83/records/m5stack-esp-emulator/2026-11-30-device-service-defaults-followup/report.md) and [servo evidence](https://github.com/m5agent/agent-work-logs/blob/8affe5ce0a5948f7b906694ebe3b1bd655055bb4/records/m5stack-esp-emulator/2026-11-30-stackchan-servo-framing/report.md).

## Issue replay and reviewer

The [qualification receipts](evidence/qualification-summary.json) give the case-level hashes and cleanup. The first Module LLM preflight used the original program on a substitute base. The merged package replay below uses the recovered original base. The no-submit flag-off display job returned SIM_VERIFIED. With the flag enabled in a separate worker, the saved Core2 transitions, gesture and Cardputer SD-read checks verified. Dial and the explicit device-input assertion returned SIM_PARTIAL. The hard-coded pronunciation validation still requires its original seed. The rebuilt images are content equivalents, with their hashes in the reviewer receipts. The original seed bytes were unavailable.

## Build and release

Run `python3 scripts/bootstrap-esp32sim-runtime.py --rom-dir ROMS --with-classic --with-tab5`. Start the Device Service with isolated state. Upload firmware via `/api/v1/artifacts`, register it through `/api/v1/firmware`, and issue the same inputs via `/api/v1/sessions`. Hash the evidence ZIP and stop the lease with `purge=0`. The Python 3.12 suite ran 2,601 tests with 11 skipped on the same source and configuration before the last migration-guide wording edits. Catalog, profile, coverage, snapshot, whitespace and PR-scope checks passed.

## Merged package and resident verification

[PR #313](https://github.com/m5agent/m5stack-esp-emulator/pull/313) merged as `d7ef480b1b7de9914f50fc085b446566f025fba4`. GitHub reported two successful checks and no unresolved review threads. The merged tree matched the tested PR head.

The merged package passed **15 issue replays**, including the recovered exact original Module LLM base. It separately passed two StopWatch stock launch and brightness checks and all eight StackChan servo poses. The watcher completed 35 leases with runtime omitted. It resolved the configured 24 esp32sim and 11 QEMU defaults. Tab5 retained its firmware-specific selection and CardputerZero remained external. The M5Stick factory UI remained partial. The first concurrent watcher pass hit legacy Flash-lock timeouts. The follow-up used matched firmware inputs and sequential retries for those devices. [Merged qualification receipts](evidence/merged-qualification-summary.json)

The primary and gateway cutover finished at `2026-11-30T12:51:14.788056+00:00`. The review worker cutover finished at `2026-11-30T12:51:31.671492+00:00`. Both drain fences found zero active work. StickC Plus2 and NanoC6 passed live gateway watch and evidence export. The live StopWatch review completed through QEMU as `SIM_VERIFIED` with submission disabled. The resident runtime-map flag read back as off. The worker launcher, state and access configuration were preserved. The rollback files restore the review worker first and then the primary and gateway. [Live receipt and rollback digests](evidence/live-cutover-summary.json)

## Additional isolated reviewer results

The flag-on reviewer was exercised on an isolated Device Service. The rebuilt MP3 and dictionary media returned matching results on both packaged runtime revisions. The pronunciation guard rejected the rebuilt image in both runs. Original pronunciation playback remains NOT RUN. The StickS3 author app was recovered and the matching boot context was reproduced byte-for-byte. The job ran through QEMU Wi-Fi and returned `E_NETWORK_PARTIAL`. The extra SPIFFS, SoftAP, SD and crash controls were rebuilt with ESP-IDF 6.1.1. They are distinct from earlier binary-pinned executions.

| Case | Runtime selected | Verdict | Error |
| --- | --- | --- | --- |
| sticks3-provisioning | qemu-wifi | SIM_PARTIAL | E_NETWORK_PARTIAL |
| filesystem-output | esp32sim | SIM_PARTIAL | E_NO_FRAME |
| fixed-softap | qemu-wifi | SIM_PARTIAL | E_NO_FRAME |
| crash | qemu | SIM_PARTIAL | E_SIM_APP_CRASH |
| joystick-unit | qemu | SIM_VERIFIED | — |
| sd-write | qemu | SIM_PARTIAL | E_NO_FRAME |

The SPIFFS job verified the guest output file and cleanup and remained SIM_PARTIAL at the overall display gate. These results and the earlier flag-on cases provide job-specific comparisons. Full managed-Linux STA and original pinned pronunciation playback remained outside the executable coverage of this release. GitHub replies and Burner submissions were not sent from the smoke tests. [Additional reviewer receipts](evidence/reviewer-followup-summary.json)

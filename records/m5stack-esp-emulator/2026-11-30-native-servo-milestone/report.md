# Native Device Service StackChan servo milestone

The [fork tag](https://github.com/m5agent/esp32sim/tree/m5-milestone-stackchan-servo-20261130) resolves to `7993285e7b82884b1d3f1bc75da2ff2962bc743f`. The Device Service patch applied cleanly. The native bootstrap built the published tag and compared its resolved commit with the lock. This record uses virtual-device validation. Hardware validation is NOT RUN.

## Behavior and default selection

The controlled Device Service comparison used fresh leases, registered merged images, typed input, serial and controller readback, and evidence export before stop. Two AtomS3U runs on each runtime produced the same GPIO41 press/release markers and RMT channel 0 counters. The Atom EchoS3R native codec fixture returned 43,128 nonzero samples in each trial. The headless Atom variants and the two cameras reached `E_NO_SIM_PROFILE` in the saved reviewer before scheduling. Both Tab5 Music Test frame reviews verified and both speaker reviews were partial. The same four-channel UserDemo microphone artifact was accepted in two legacy leases and rejected by esp32sim with `invalid_audio_fixture`. The native runtime rejects the legacy PaperColor network profile, StickS3 provisioner and StopWatch managed STA path.

The prior StackChan peripheral fixture still requires its original magnetometer and power telemetry assertions. The servo change has direct eight-pose evidence. The existing Basic v2.7 case expects charge state when the battery is absent. See the [earlier default comparison](https://github.com/m5agent/agent-work-logs/blob/73487ec9db357488a828765a87ad71e1b45a9c83/records/m5stack-esp-emulator/2026-11-30-device-service-defaults-followup/report.md) and [servo evidence](https://github.com/m5agent/agent-work-logs/blob/8affe5ce0a5948f7b906694ebe3b1bd655055bb4/records/m5stack-esp-emulator/2026-11-30-stackchan-servo-framing/report.md).

## Issue replay and reviewer

The [qualification receipts](evidence/qualification-summary.json) give the case-level hashes and cleanup. The Module LLM replay used the original program and a separately recovered base image. Replay of the prior exact base digest is NOT RUN. The no-submit flag-off display job returned SIM_VERIFIED. With the flag enabled in a separate worker, the saved Core2 transitions, gesture and Cardputer SD-read checks verified. Dial and the explicit device-input assertion returned SIM_PARTIAL. The hard-coded pronunciation validation still requires its original seed. The rebuilt images are content equivalents, with their hashes in the reviewer receipts. The original seed bytes were unavailable.

## Build and release

Run `python3 scripts/bootstrap-esp32sim-runtime.py --rom-dir ROMS --with-classic --with-tab5`. Start the Device Service with isolated state. Upload firmware via `/api/v1/artifacts`, register it through `/api/v1/firmware`, and issue the same inputs via `/api/v1/sessions`. Hash the evidence ZIP and stop the lease with `purge=0`. The Python 3.12 suite ran 2,601 tests with 11 skipped on the same source and configuration before the last migration-guide wording edits. Catalog, profile, coverage, snapshot, whitespace and PR-scope checks passed. Resident results will be appended after qualification of the merged package.

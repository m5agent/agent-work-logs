# Guest CPU progress hardening report

The follow-up covers [esp32sim #1](https://github.com/m5agent/esp32sim/pull/1) and [m5stack-esp-emulator #349](https://github.com/m5agent/m5stack-esp-emulator/pull/349).

The fork saturates the two retirement subtractions and checks their invariants in debug builds. The ESP32-S3 machine fixture executes one synthetic stub return and checks that both per-core retirement values stay flat. The Xtensa test feeds a compiled trap result through the block retirement path and checks that the faulting instruction contributes zero.

Virtual-device validation exercised the host through the Device Service HTTP API on Cardputer-ADV. The [summary](evidence/cardputer-adv-summary.json) binds the guest samples to the firmware, ROM, runtime executable and control patch hashes. Two successive GET requests returned advancing counters. The harness held a real runtime sample in the host, sent keyboard input `a` for 120 ms, and stopped the session with history retained. Input and stop completed while the GET was pending. The pending GET then returned stopped state with the telemetry field omitted. The harness captured a frame and requested its evidence ZIP before stopping the session.

## Reproduction

From the fork checkout, put `CARGO_TARGET_DIR` inside ignored scratch storage and run `cargo test --workspace -j 4`. From the host checkout, build its pinned runtime using `scripts/bootstrap-esp32sim-runtime.py` with the matching ROM set. Set `M5_ESP32SIM_RUNTIME_DIR` to the staged runtime and `PYTHONPATH=platform/tools`, then run the [harness](code/check_live.py) with Python 3.12 and a merged Cardputer-ADV image matching the summary. Run from a fresh scratch worktree to keep its private evidence and session state isolated.

The firmware used for the host test reset repeatedly. This run exercises CPU sampling, request concurrency and cleanup. Application readiness is NOT RUN. The compiled trap regression exercises the accounting handler using a modeled compiled result. Physical hardware is NOT RUN. The source changes can be reverted independently. The tagged runtime lock and patch remain paired for a later release.

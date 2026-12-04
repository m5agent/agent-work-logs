# Core P4X browser multi-touch

## Scope

Source base `28f532aa4a137dc37cabb4912bb3ffac7f52d023`, candidate `4f0e12b00f33d77cc87c6c60b5069c79aa8b74cb`. The emulator page sends one JSON message per contact transition. Core P4X consumes those messages via its native indexed-contact implementation.

```json
{"t":"touch-contact","slot":2,"x":220,"y":270,"down":1}
```

Each slot has an independent move sample. The page flushes the most recent sample before release and caps the number of active pointers at five. Legacy `touch` remains available. The Worker forwards the message through `esp32sim_in_text`. The board parser rejects invalid indices, coordinates and states. Reverting the source commit removes the indexed web route and restores the page's previous input handler.

## Firmware and ROM provenance

Core P4X multi-touch uses the merged image from `m5agent/m5stack-firmware-archive` at `31f7d1dbb9e19f08ca6c4ac286d1f6e131eb2468`, SHA-256 `bf74435f2baed7f944d3a6f789b76526f1c9dcd01bee5f4b7a23a8c95da3ab77`. The P4 rev 300 ROM SHA-256 is `90e723f71fe4701adee7e40bfab6971d8ecf5e356f4d5a81e77743248abc3a97`. The other ROMs match the released manifest or the pins in `tools/fetch-rom-elfs.sh`.

## Reproduction

Run the two strict Clippy checks, the CI release workspace tests, and the WASM manifest list in the repository's CI workflow. Run the pointer tests with `node --test tools/touch-input-test.mjs`. For native Core P4X use `tools/corep4x/run.sh` and `tools/corep4x/check.py` for each firmware case.

For Chrome, serve a local copy of `web/` with the built WASM and a temporary manifest naming `m5stack-corep4x`, 16 MiB flash and 32 MiB PSRAM. Load the ROM and merged flash image via the manifest, then point the [headless CDP replay](code/browser-replay.mjs) at its run page. This sends three touch presses and three releases to the actual panel. The guest reports the contact count and coordinates over serial.

## Platform integration

Advance the esp32sim source pin in the [Core P4X platform integration](https://github.com/m5agent/m5stack-esp-emulator/pull/416), rebuild the vendored WASM, and carry the forwarding contract into `platform/web/vendor/esp32sim/worker.js`. Keep the platform Worker's existing message and acknowledgement contract. Its `text` operation already forwards arbitrary JSON, including `slot`, to `esp32sim_in_text`. In `public-browser-runtime.js`, validate integer slots 0–4 for the Core P4X browser profile, encode indexed messages, and let releases pass the same running or paused checks. In `public.js`, track contacts by pointer ID for both the panel and shell inputs, track holds by slot, keep native coordinate transforms, and clear contacts on release, cancel, lost capture, blur, reset and disposal. Flush each most recent move before its release, with at least 8 ms between normal move samples per slot. Preserve the current one-contact path for other profiles.

## Checks

| Layer | Result | Evidence |
|---|---|---|
| Build | PASS | Both Clippy invocations with `-D warnings` passed on stable Rust 1.100.1. The WASM section check passed. |
| Native suite | PASS | 2,188 passed, zero failed, 35 filtered. Four JIT integration cases in the first run failed when the default Node binary could not start. The full rerun with Node 22.14.0 passed. |
| Page sampling | PASS | All nine Node tests passed, including overflow, coalescing, release ordering and teardown. |
| WASM replays | PASS | All 16 CI manifests and the JIT handoff passed with Node 22.14.0. See the [summary](evidence/wasm-manifest-summary.txt). |

WASM SHA-256 `9b71cab4fd52cf58591ccb0cbc9cd08345bc435ee8d2d56fdde7d23f61f735b4`. The initial Chrome replay reached three contacts. The replay sent the two remaining points as a single release event, which removed both points. The corrected CDP replay explicitly ends one pointer per step.

## Virtual-device validation

- Chrome headless, the production run page and Worker, and the 480 × 480 Core P4X WASM model reported `1 → 2 → 3 → 2 → 1 → 0`. Observed guest coordinates were (144, 168), (288, 230), and (221, 283). The target closed and the isolated Chrome and HTTP server stopped. See the [serial and framebuffer summary](evidence/browser-replay-summary.txt).
- Native Core P4X display, IMU, touch, multi-touch and factory UserDemo passed their existing checkers. The native multi-touch fixture reported `1 → 2 → 2 → 1 → 0`. See the [native firmware, frame and input summary](evidence/native-replay-summary.json).

## Paired CPU timing

Five alternating main/candidate pairs plus five main/main controls per demo. Use the CI ROMs and manifest images, `--boot rom --max-seconds 30 --no-dump` and `/usr/bin/time -p`. Record the sum of the CLI's per-core instruction counts and hash stdout. Times are median user CPU seconds.

| Demo | Main | Candidate | Main/main first | Main/main second | Instructions |
|---|---:|---:|---:|---:|---:|
| S3 hello | 0.31 | 0.31 | 0.31 | 0.31 | 18,710,559 |
| C3 hello | 3.36 | 3.55 | 3.46 | 3.46 | 4,800,000,000 |
| C6 hello | 2.04 | 2.04 | 2.12 | 2.11 | 4,800,000,000 |
| Pocket Tank | 52.20 | 49.39 | 54.18 | 57.59 | 10,767,295,219 |

Each demo produced identical instruction counts and console hashes across all runs. The C3 candidate was slower in all five candidate pairs. The median was 5.7% above the paired main median. This is a host CPU timing observation. The [individual samples](evidence/hello-benchmark-summary.txt) retain the main/main variability. Pocket Tank produced identical console bytes and instruction counts across all 20 samples. Its main/main controls varied materially. See the [individual Pocket Tank samples](evidence/pocket-tank-benchmark-summary.txt) and the [runner](code/benchmark.py). The first collector invocation stopped before recording a sample because its parser expected a single total where the CLI reported per-core counts. The rerun sums the per-core counts.

Physical hardware and platform vendoring were outside this validation run.

## Native Restart review follow-up

Revision `e603ab27e56cf1d073d8498ef84672d172f6eea6` releases held slots and discards queued pointer moves before sending the native reset. Old pointer moves and releases are ignored once the contact map is cleared. The protocol table also identifies Tab5 as an indexed-contact receiver and Core P4X as the board with five contacts enabled in the page.

**PASS (virtual-device validation).** Start `esp32sim --chip p4 --board m5stack-corep4x --boot rom --rom <pinned-P4-rev300-ROM> --flash-image <recorded-touch-image> --flash-mb 16 --psram-mb 32 --console both --no-dump --web <test-port>`. In Chrome open `run.html`, hold two touch points on the 480-pixel-wide display, and trigger Restart while both are held. The WebSocket sent slot 0 up and slot 1 up before reset. ROM boot markers increased after reset. Moving and lifting the old pointers sent no additional touch messages. A new tap reached the guest, which reported one point then zero. The firmware SHA is in the original execution record. The runtime, ROM, canvas digest and WebSocket sequence are in [the restart evidence](evidence/native-restart-summary.json). The test browser and owned emulator were stopped after capture.

**PASS (host checks).** Node 22.23.5 and Rust 1.100.1. The following ran serially under `nice`.

- `node --test tools/touch-input-test.mjs` passed 10 tests.
- `cargo clippy --workspace --all-targets -- -D warnings` exited 0. Cargo reported one existing unused-dependency manifest warning.
- `cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings` exited 0 with zero warnings.
- `ESP32SIM_ROM_DIR=<roms> cargo test --release --workspace -- --include-ignored --skip external_` passed 2188 tests with 0 failures, 0 ignored and 35 filtered. The C3 and S31 ROMs match the pins in `tools/fetch-rom-elfs.sh`.

The PR base `28f532aa4a137dc37cabb4912bb3ffac7f52d023` is an ancestor. Physical hardware and a new browser-WASM execution were NOT RUN for this native Restart follow-up. To revert the follow-up, revert `e603ab27e56cf1d073d8498ef84672d172f6eea6`.

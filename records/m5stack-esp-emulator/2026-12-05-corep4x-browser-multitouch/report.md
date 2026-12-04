# Core P4X browser multi-contact touch

Core P4X forwards browser slots 0–4 through esp32sim to CST3530. The host coalesces pointer moves per slot, flushes pending moves and releases held contacts before reset or stop. Other boards retain their prior encoding.

- esp32sim source `e603ab27e56cf1d073d8498ef84672d172f6eea6`
- WASM SHA-256 `8db166c9c3a9ac7baf7ee215c0246914bd99781e2fd5b8f7801ae513f9630644`
- Platform commit `84c97b74c4aa7f108febbffedbfcbf25697ba9d6`
- Firmware archive commit `31f7d1db`

| Fixture | Input SHA-256 | Guest observation |
| --- | --- | --- |
| display | `37de37e35da548ad3ba05336cc9b503e42438a436f932c5c30f88feba6657ac9` | Board 31 and six exact RGB swatches |
| touch | `ed2f533f17c3e44d41d23457c1b55c8479ea77a8c4f75de3f185f21da9e26332` | Touch clicked at serial marker and different framebuffer hashes |
| multi-touch | `bf74435f2baed7f944d3a6f789b76526f1c9dcd01bee5f4b7a23a8c95da3ab77` | Touch points: 1, 2, 3, 2, 1, 0 |
| rtc | `3315af77d6e88abb64425f5b500273454b485ede61c0a36de8c2678340883666` | RTC time set to 2026/11/04 12:34:56 |
| battery | `c625881e476f7b6c95ab83884a954b14a050e3e5c2eb3c2d19bd87452bf00ea9` | Battery: 3900 mV, level: 75%, state: Not charging |
| imu | `ef9537c479e1dbbf9ecc2a8a3f9f5558753faab54e71b12899e161bf27dda991` | IMU enabled: yes, stationary accelerometer and gyroscope samples |
| user-demo | `858b1c2194a9be201731c141ce87f4887149affef36b343cbc9761fddb278970` | 300-pixel swipe reached Function with expected screen pixels |

All seven Core P4X cases ended with zero esp32sim Workers and zero workbench iframes. The CoreS3 tap changed the firmware display. Tab5 accepted the native raster coordinate (83, 755), and its ADC selection pixel changed from 74 to 255 with the pinned C6 sidecar.

The first Chrome run timed out on partial release with the default CDP path. Synthetic pointer mode then rejected a second touchStart. The passing run used one touchStart, updated the active set via touchMove, and ended with touchEnd. See the browser summary for hashes, slot order and run results.

Use the platform's `bootstrap_browser_runtime.py`, `build_public_site.py` and `test_public_esp32sim_corep4x_guest.mjs` at the identified source commit. The Core P4X fixture manifest lists each binary path and SHA-256.

Physical hardware, an independent native guest replay, and deployment were not run. The Port A stack diverges at the native esp32sim lock and needs a combined pin when the stacks are integrated.

## Port A integration follow-up

The Port A stack landed while the PR was open. The updated PR retains the native lock from platform main and the browser WASM from the replay. An export comparison found identical browser runtime, firmware input and device assets. The only asset differences were the Port A Unit catalog and Unit runtime profiles. [Export comparison](evidence/integrated-export.json)

## PR #417 review follow-up

Source [`b9814d938984dc496530287343250a5be54ddee2`](https://github.com/m5agent/m5stack-esp-emulator/commit/b9814d938984dc496530287343250a5be54ddee2). The branch already contained the verified main base `a312cfd4c7e6ed42447b88b352404a0941ae1e8e`.

The stop path now sends each held contact release and waits for its Worker acknowledgement for up to 250 ms before aborting. Stop, Restart, device selection, and pagehide use the same teardown. Core P4X uses the fallback canvas's individual pointer phases. The Node contract covers the release order, an already pending release, the acknowledgement timeout, an unavailable Worker, and two fallback pointer starts.

In headless Chrome with WebGL disabled, the generic canvas reported two contacts. Restart acknowledged the two slot releases before Worker termination. The new guest's initial LCD image matched the original zero-contact frame. Raw-canvas counts were 1 → 2 → 3 → 2 → 1 → 0. The CoreS3 guest redrew on a single tap. Each run ended with zero dedicated emulator Workers and zero iframes.

The fresh static export used the reviewed esp32sim runtime and firmware archive `31f7d1dbb9e19f08ca6c4ac286d1f6e131eb2468`. The public summary includes the input sequence, acknowledgement order, runtime, firmware, manifest and frame hashes. Browser session identifiers are omitted. [Follow-up evidence](evidence/review-followup-summary.json)

Build the pinned browser runtime with `bootstrap_browser_runtime.py` and export it with `build_public_site.py --browser-runtime <runtime> --output <site>`. Serve the export on an isolated port and set `M5_BROWSER_SITE` to that origin. Retrieve the two merged BINs through Git LFS at the archive revision above. Reproduce with the checked-in `test_public_esp32sim_corep4x_guest.mjs` using `M5_COREP4X_CASE=multi-touch`. Set `M5_COREP4X_FIRMWARE` to the Core P4X merged BIN. Enable `M5_COREP4X_TOUCH_LIFECYCLE=1` to exercise fallback and Restart. The harness disables WebGL and exposes the fallback canvas hidden by the raw-frame layout. Run `test_public_esp32sim_guest.mjs cores3-touch` for the control case with `M5_DOCS_FIRMWARE` pointing to a directory containing `cores3/touch/touch.ino.merged.bin`. Python platform and docs suites, all four validators, the Node contracts, diff and PR scope checks passed. This follow-up exercised the browser-WASM lane. Physical hardware and native service validation were NOT RUN.

Both GitHub Actions runs completed successfully on the recorded head. Each run passed platform-contracts and network-namespace-policy. [push workflow](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/47400089817) [pull_request workflow](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/47400100952)

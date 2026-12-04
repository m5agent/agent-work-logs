# Core P4X simulator platform

The integration uses one device catalog entry and explicit profiles for Device Service and browser WASM. Native Core P4X loads the P4 executable and ECO5 ROM. Tab5 continues to select the ROM from the image and load its C6 assets. The browser uses the same Core P4X board identifier and shows the native 480 × 480 raster for pointer input.

Both runtime builds use esp32sim source `28f532aa4a137dc37cabb4912bb3ffac7f52d023`. Firmware comes from the [archive at the validated revision](https://github.com/m5agent/m5stack-firmware-archive/tree/31f7d1dbb9e19f08ca6c4ac286d1f6e131eb2468/devices/corep4x). The native service patch adds a Core P4X drag with 16 ms move spacing in guest time. The other boards retain their prior drag timing. Both loaders accept the factory partition offset of `0x9000` for the verified image digest.

## Native Device Service

The first factory image submission failed during partition validation. After the layout fix, the original sparse drag remained on Startup. The rebuilt runtime reached Function with the same uploaded factory image and the 300 px drag. The six Arduino probes produced board ID 31 and their expected serial or framebuffer markers. Each case used its own API session and requested an evidence ZIP before stopping. The [native receipt](evidence/device-service.json) records the firmware, runtime, ROM, frame and ZIP SHA-256 values.

Reproduce using `scripts/bootstrap-esp32sim-runtime.py --with-corep4x` and the `tests/firmware/corep4x/run_service.py` runner in the platform checkout. The runner requires a dedicated Device Service and a local copy of the archive. Add `--with-tab5` to bootstrap when reproducing the Tab5 regression.

Rollback consists of reverting the integration commit and restoring the previous runtime pin and corresponding binaries. No live service or Pages release was changed.

## Browser WASM

The public workbench initially admitted and booted Core P4X while its fallback model covered the starting coordinate on the 2D touch canvas. The browser recorded no gesture samples on that attempt. The corrected workbench shows the 480 × 480 native raster unobstructed when the guest begins rendering.

The three cases ran on an isolated static export. The factory gesture traveled from (390, 245) to (90, 245) under 2× CDP CPU throttling. All 61 down samples reached the Worker in 1,030.9 ms of wall time and 594.1 ms of guest time. Median gaps were 16.8 ms wall and 10.5 ms guest. The longest gaps were 43.3 ms wall and 16.2 ms guest. The final Function toolbar and SD icon matched the guest-frame oracle. The observed cadence passed with the existing input forwarding. Each Stop left zero Workers and iframes.

The [browser receipt](evidence/browser.json) contains the asset, firmware, WASM and ROM hashes. Reproduce with the platform's `bootstrap_browser_runtime.py`, `build_public_site.py` and `platform/tests/test_public_esp32sim_corep4x_guest.mjs` on an isolated local export.

## Checks

The initial platform suite exposed seven stale inventory or documentation assertions and one test affected by a real native installation inherited through the environment. The final isolated run discovered 2,635 tests. It passed 2,624 with 11 skipped. All 36 Node 20 contract scripts, the 55 focused platform and documentation checks, the four inventory validators and the Git diff and PR scope checks passed.

Physical hardware and the full runtime matrix were NOT RUN.

## 2026-12-05 review follow-up

Platform commit `fbc9171a3811aee9ca40b160818b89466be22309` addresses the review of PR #416. The pinned
WASM web input exposes one touch contact. Core P4X canvas input keeps
one pointer through release, cancellation or capture loss. Three Chrome
CDP contacts reached the canvas and the guest reported one active contact
followed by zero. Browser startup, touch, RTC, fixed battery readback,
stationary IMU and the factory Function swipe passed their case-specific
assertions. Tab5 exercised the C6 sidecar and the ADC screen touch.
CoreS3 exercised its single-finger touch example. Every case ended with
zero simulator Workers and iframes.

Reproduce the Core P4X runs with the archive fixtures under
`tests/firmware/corep4x/cases.json` and the pinned browser bundle.
Export with `build_public_site.py --browser-runtime <bundle> --output <site>`,
serve the export locally and run `test_public_esp32sim_corep4x_guest.mjs`
with `M5_BROWSER_SITE`, `M5_COREP4X_CASE` and `M5_COREP4X_FIRMWARE`.
The Tab5 and CoreS3 harnesses are `test_public_esp32sim_board_guest.mjs tab5`
and `test_public_esp32sim_guest.mjs cores3-touch`. The summary retains
hashes and bounded observations. Raw browser reports and target IDs
were omitted.

- Python 3.12 platform suite 2,624 passed, 11 skipped.
- Node 20 contracts passed, 36 scripts.
- Four generated-data validators, docs checks (53 passed), diff check and PR scope passed.
- NOT RUN for this follow-up. Physical hardware, the full runtime matrix
  and a new native Device Service run. The original native evidence remains
  in the baseline. Browser multi-contact delivery requires a runtime update.

[Browser review evidence](evidence/browser-review-summary.json)

## 2026-12-05 touch lane clarification

Platform commit `5090568ab4fc6a8450cc1b2212514ae99f946440` documents the browser WASM single-contact input
and the Device Service board `contact` command with five indexed slots.
The catalog, workbench copy and project status describe the same limits.
Snapshot regeneration produced identical bytes.

The Node regression sends a primary mouse pointer and an overlapping
primary touch pointer through the actual workbench handlers. The mouse
retains drag ownership through release. Removing the ownership guard in
an in-memory copy makes the expected event sequence fail. The Device
Service command translation accepted IDs 0–4 for down and up and rejected
ID 5.

Python 3.12 with the CI dependencies ran 2,635 platform tests with
2,624 passed and 11 skipped. All 36 Node 20 scripts, four validators,
53 focused documentation checks, diff and PR scope checks passed. The
first snapshot invocation failed because Pillow was missing. The initial
Node PATH probe selected a host executable with a missing library.
Both prerequisites were corrected before the final checks.

New guest and physical runs were NOT RUN. The preceding virtual-device
evidence used Core P4X and firmware
`bf74435f2baed7f944d3a6f789b76526f1c9dcd01bee5f4b7a23a8c95da3ab77`.
The [browser run](evidence/browser-review-summary.json) observed one
guest contact from three canvas pointers, then zero on release. The
[native run](https://github.com/m5agent/m5stack-esp-emulator/blob/fbc9171a3811aee9ca40b160818b89466be22309/docs/evidence/2026-12-04-corep4x/device-service.json)
observed three simultaneous guest contacts from indexed board commands.
Five is the service command capacity established by the host contract.

[Follow-up contract evidence](evidence/touch-lanes-contract-summary.json)

Both GitHub jobs passed for the [pull request run](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/47377231536) and the [push run](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/47377219819).

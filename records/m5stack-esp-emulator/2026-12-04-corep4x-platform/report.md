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

# Review follow-up for Core P4X

The previous silver theme selector changed Cardputer, Cardputer-ADV and CardputerZero. The selector now uses the Core P4X device ID. The other new shell styles use that same selector. The DOM and model power hints are also restricted to Core P4X. The workbench raw-frame CSS preserves its existing specificity for other devices.

The fallback regression in `test_model_shell.mjs --case fallback-styles` compares the body, generated glass, screen and controls against the checked-in Chromium snapshot. Its baseline is `7cb945d6202fe71424557b9847956f9378b5ff64`. The same test failed on `6620559c34554cbe39a38d98a34616ea262c6e4f` with the exact three changes in the [regression summary](evidence/regression-summary.json). The fixed export produced pixel-identical fallback captures of those three devices plus CoreS3, Core2 and Tab5.

The rear model adds a vertical Wi-Fi SDIO socket and a horizontal MIPI CSI socket. Gallery 08 and the C157 specifications identify the photographed locations and interfaces. The geometry is a visual reconstruction. [Official gallery and specifications](https://docs.m5stack.com/en/core/CoreP4X)

## Reproduction

Run `npm run catalog`, `npm run check:controllers`, `npm run check:input-picking`, `npm run check:demo` and `npm run build` in the model checkout. In the platform checkout, run `python3 platform/tools/sync_visual_models.py --source <model-checkout> --check`, the full Python suite, `npm --prefix platform/tests run test:contracts` and the repository validators. Build the browser runtime with `bootstrap_browser_runtime.py` and use `build_public_site.py` to export it. Serve the export locally, select Core P4X, select the local Touch firmware, start, and click and release once on the device screen. Repeat with Chromium's WebGL disabled. Click the rendered power cap and stop each run.

The [browser summary](evidence/browser-summary.json) binds the two guest runs to the manifest, WASM and firmware hashes. The 480 × 480 screen updates shared the raw frame sequence in each lane. The guest serial coordinates matched the injected press and release locations. Each Stop left zero Workers and iframes. Power-cap input stayed inactive.

The browser summary omits browser session identifiers and local environment paths. Its receipt hashes identify the unabridged local captures. The official comparison photo remains available from its original publisher.

## Integration

The platform branch rebased onto the captured main SHA. The generated snapshot was regenerated and the ledger retained its existing entries. PR #434 at `4fa4ccdea4e2fed2848f30b4c7db5f88e03c0204` was trial-merged locally. Two documentation conflicts were resolved locally by regenerating docs/project-snapshot.md and retaining both appended sections in docs/validation-ledger.md. Browser source merged cleanly, and the three affected Node contracts passed.

Revert the final review commit to roll back the styling, test and vendor changes together. Physical hardware, native Device Service and the full guest matrix were not exercised by this visual review.

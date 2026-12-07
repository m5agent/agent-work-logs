# Reproduction and limits

## Source and preparation

Check out the platform and model commits in README. The model CAD source is M5_Hardware at commit `99e69e112c7a01adad03a2b63edadb4ef439b10d`. The normalized shell retains the MIT notice and the source hash in model provenance. The port inserts and rear electronics are simplified. The browser board profile does not advertise a power-key state machine.

Use Node 22 and the pinned browser runtime for the platform checkout. Obtain the `touch` case listed in `tests/firmware/corep4x/cases.json` and verify its SHA-256 against the receipt. The export command verifies the runtime and ROM bytes before serving.

```sh
python3 platform/tools/build_public_site.py --browser-runtime "$RUNTIME" --output "$SITE"
python3 -m http.server 18992 --bind 127.0.0.1 --directory "$SITE"
```

In a second shell, with the platform test dependencies installed:

```sh
M5_BROWSER_SITE=http://127.0.0.1:18992/ M5_COREP4X_CASE=touch M5_COREP4X_FIRMWARE="$FIRMWARE" M5_BROWSER_EVIDENCE="$EVIDENCE" node platform/tests/test_public_esp32sim_corep4x_guest.mjs
node platform/tests/test_model_shell.mjs --case controller:corep4x   --case controller:cores3 --case controller:tab5 --case controller:core2   --case controller:atoms3 --batch-size 1
```

The guest console recorded a touch click at (236, 238) from the 3D display. Worker input showed the same coordinates on contact and release, with slot 0. The 3D and flat display reported the same frame sequence. The end-of-run receipt showed zero Workers and iframes.

For the fallback, open `platform/web/device.html?device=esp32-p4/corep4x` in Chromium with `--disable-webgl`. The DOM shell measured 430 × 430 CSS pixels and its screen 346 × 346. The power control extended off the left edge and the photo tab was hidden.

The model catalog, controller dynamics, input-picking, demo and build checks passed. The legacy `npm run check` stops on CoreMatrix's missing `lcd` component in both the base and model head. Platform frontend contracts and targeted catalog, docs and vendor tests passed. The full platform suite completed 2,656 tests with 11 skips and no failures. The runtime coverage, peripheral catalog, QEMU profile and project snapshot validators passed.

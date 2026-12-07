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

## Review follow-up

The supplied file named official-back.jpg matches gallery 03, which shows the
retail box. Gallery 08 and the dimension drawing show the product's stock
rear with its black PCB exposed. The STL's exploded components align to the
assembled housing by translations along Y of +193.992496, +93.207376 and
+292.511425 mm. The translated components partition all 10,806 assembled
triangles at 0.01 mm matching precision. The 5.15 mm part is the front bezel.
The rear perimeter measures 54 × 54 × 12.901235 mm and reaches Z = −11.75 mm.
The reconstructed board closes the central pocket 5.4 mm inside the lip.
The four M3 insert centers follow the 44.5 × 44 mm drawing.
[Official product gallery and drawing](https://docs.m5stack.com/en/core/CoreP4X)

Use the same export and firmware procedure above at the follow-up source
commits. The [checked-in model shell test](https://github.com/m5agent/m5stack-esp-emulator/blob/6620559c34554cbe39a38d98a34616ea262c6e4f/platform/tests/test_model_shell.mjs)
exercises the fixed cap ray, focused P key and disabled DOM button.
The [checked-in guest test](https://github.com/m5agent/m5stack-esp-emulator/blob/6620559c34554cbe39a38d98a34616ea262c6e4f/platform/tests/test_public_esp32sim_corep4x_guest.mjs)
provides the guest instrumentation. The visual replay used Chromium
`--enable-gpu --use-angle=metal` and a separate `--disable-webgl` launch.
Click the workbench LCD in both and observe the matched Worker contact pair,
guest serial click and 480 × 480 frame sequence. Rotate the Metal model left
and click the cap, then repeat with the DOM button in the fallback. Both
left the error banner hidden and produced zero power input messages.

The fallback measured a 430 × 430 px body, 400 × 400 px glass with 24 px
corners, and a 346 × 346 px active area with 2 px corners. The photo selector
was visible and disabled, correcting the original report's wording.
CoreS3, Tab5, Core2 and AtomS3 were checked visually in the same export.
The PCB and its hardware are a photo-guided reconstruction. The measurement
does not establish a PCB fit, physical-device behavior or electrical accuracy.

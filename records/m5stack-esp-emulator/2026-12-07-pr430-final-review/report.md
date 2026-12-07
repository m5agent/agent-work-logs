# Core P4X final re-review

Reviewed PR #430 at `3cc91c32a92d6015c6f0592365e859ca71a561f2` against `7cb945d6202fe71424557b9847956f9378b5ff64`, with model source
`b9351686340cdfa1a63111663a8effe147fdab27`. The previous head was `6620559c34554cbe39a38d98a34616ea262c6e4f`.

## Findings

- Fixed P2 in `platform/web/device-shell.css:405`. The silver gradient applies
  only to `data-device="corep4x"`. The layout, hint, and power-control additions
  are keyed to Core P4X. Temporarily substituting the former
  `data-theme="silver"` selector reproduced the Cardputer, Cardputer-ADV,
  and CardputerZero failures at `platform/tests/test_model_shell.mjs:732`.
  The restored test matched six devices to the base.
- Fixed P2 in `docs/project-snapshot.md`. PR #430 merged cleanly onto the
  pinned main base and the snapshot check passed.
- Fixed P3 in `src/devices/corep4x/rear.js:72` in the model source. Mount-scaled
  estimates from the [official photo](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1302/C157_CoreP4X_main_pictures_08.jpg)
  agree approximately with the vertical SDIO and horizontal CSI sockets.
  `docs/research/corep4x/modeling.md:35` identifies the reconstruction.

## Trial merge and reproduction

Start from main `7cb945d6202fe71424557b9847956f9378b5ff64`. Merge PR #430 at `3cc91c32a92d6015c6f0592365e859ca71a561f2`, then PR #434 at
`4fa4ccdea4e2fed2848f30b4c7db5f88e03c0204`. Both changes to `docs/project-snapshot.md` and
`docs/validation-ledger.md` conflict in the second merge.
Retain the Core P4X fallback and rear socket re-review entry, the browser
reference startup entry, and the Tab5 companion archive and browser reference
guard entry in the ledger. Regenerate the snapshot with
`python3 platform/tools/project_snapshot.py --write` using the test dependencies.
The resulting trial tree was `216aaa91111088a4267231eee22682314f913c16` at local merge commit `bb62a7d60ff737faac2fb655d729b4cd770613e0`.

On the head, run `sync_visual_models.py --source <model-worktree> --check`,
`npm --prefix platform/tests run test:contracts`, the full platform Python
suite, the four project validators, and `check_pr_scope.py`. Repeat the
contract and Python runs on the combined tree. The Python command is
`PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'`.
Python 3.13.15, Pillow 13.0.0, littlefs-python 0.19.0, and Node 22.23.5
were used. The two LittleFS fixtures passed in a follow-up with
`M5_PYTHON_DEPS` set to the venv package directory.

Export with `platform/tools/build_public_site.py --browser-runtime <verified-runtime>
--output <export-directory>`. The export reused the source-built public runtime
and verified its pinned manifest and asset hashes. In fresh Chromium
`156.0.8078.4` with ANGLE Metal, select Core P4X and start the default
reference once. It downloaded the archived Touch firmware with SHA-256
`ed2f533f17c3e44d41d23457c1b55c8479ea77a8c4f75de3f185f21da9e26332`. The 480 × 480 framebuffer changed from sequence
`4` to `6` and UART printed
`Touch clicked at 239, 239`. The guest touch messages reported matching press and
release coordinates. Stop left zero dedicated Workers and iframes.

A separate Chromium launch with WebGL disabled showed the Core P4X fallback and
the three Cardputer family fallbacks. The 3D render showed both recessed sockets.

## Limits

Physical hardware and native Device Service firmware validation were outside
this browser re-review. Remaining optional Python skips covered Bumble, the
pinned UIFlow compiler and the pinned UIFlow source checkout. The trial merge
was local. GitHub reported both PR #430 checks green and the pinned head mergeable.

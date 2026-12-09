# Core P4X exterior re-review

The review compares the C157 model at `d1abae48bf3e9507f04376b2fc4c58cdb488c9cd` with
platform PR #430 at `6620559c34554cbe39a38d98a34616ea262c6e4f`. The browser validation
uses a local combined export with PR #434 at `4fa4ccdea4e2fed2848f30b4c7db5f88e03c0204`
and main at `7cb945d6202fe71424557b9847956f9378b5ff64`. Only the generated
project snapshot conflicted and was regenerated in the scratch tree.

## Geometry and provenance

The independently fetched STL hashes to
`050de2b1b9825abcbb556d26cbda8f9cd9435a4c89713f5b5161fd09b538c853`.
Its three exploded components partition all 10,806 assembled faces at 0.01 mm
quantization after Y translations of +193.992496, +93.207376 and +292.511425 mm.
Comparing the rendered triangle positions directly with the STL finds zero missing
or extra faces with maximum vertex error below 0.000001 mm.

The CAD enclosure measures 54 × 54 × 23.5 mm. The rendered assembly bounds with
artwork disabled and interaction volumes excluded are 54.25 × 54.4 × 23.6 mm.
Glass and LCD measure 50.1 mm and 43.2 mm square respectively. Both are centered.
The four brass inserts are spaced 44.5 × 44 mm. The rear PCB, header and
shield placements are reference reconstructions. The license copy matches the
MIT license in the official CAD repository at the pinned commit.

- [C157 drawing](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1302/C157-CoreP4X_model_size.pdf)
- [C157 gallery](https://docs.m5stack.com/en/core/CoreP4X)
- [Pinned STL](https://github.com/m5stack/M5_Hardware/blob/99e69e112c7a01adad03a2b63edadb4ef439b10d/Products/C157_CoreP4X/Structures/CoreP4X.stl)

## Reproduction

1. Check out both reviewed revisions and the platform base in isolated worktrees.
   Trial-merge #430 and #434 on the platform base and run
   `python3 platform/tools/project_snapshot.py --write` at each snapshot conflict.
2. Use Node 22 and Python 3.12 with Pillow and littlefs-python 0.19.0.
   Run the model npm catalog, dynamics, picking, demo and build checks.
   Run the legacy aggregate check on HEAD and on `edaf1d5`.
   Run both platform Python suites, Node contracts and inventory validators.
3. Build esp32sim with `platform/tools/bootstrap_browser_runtime.py --fetch-rom`.
   Export the combined site with `platform/tools/build_public_site.py` using
   that runtime and the validated QEMU, C61 and LittleFS payloads from release
   `pages-20261205-59ffcde9`. Generate the browser documentation SD fixture
   using `platform/tools/browser_docs_sd_fixture.py`.
4. Open the static export in fresh Chromium contexts. Start the bundled reference
   selection for Core P4X, click the shell LCD, compare the recorded touch and serial
   echo, verify the new guest frame and the frame sequence, click the power cap,
   then check for Worker and iframe cleanup. Repeat with WebGL disabled.
   Verify GPIO 35 power input on the StickC Plus2 control board.

The side-view landmarks are listed below in front-oriented model coordinates
(`+X` right, `+Y` up and `+Z` towards the LCD). Use the face anchor for insets
and the enclosure bounds for outer size.

| Landmark | Model anchor (mm) | Official comparison |
| --- | --- | --- |
| Left power cap | (−26.8, +13.3, −2.4) | Upper left cutout |
| USB-C debug | (−26.8, 0, −0.6) | 9.04 × 3.26 left cutout |
| Port A | (−26.8, −14, −2.5) | 10.2 × 5.23 lower-left cutout |
| USB-C host | (0, +26.8, −2.5) | 9.05 × 3.27 centered top cutout |
| Top slot inset | (+6.8, +26.2, +2.35) | Top slot near the display-side edge |
| USB-A host | (−10.3, −26.85, −3.55) | Lower left rectangular opening |
| Ethernet | (+8, −26.85, −1.32) | 16.3 × 11.55 lower right opening |
| M5-Bus | (+18.95, 0, −10.63) | Left column from the rear, 2 × 15 |
| Base PwrCom | (+23.65, −10.3, −8.85) | Lower-left rear socket |
| Battery | (−21.3, −6.15, −8.85) | Rear right near Port A |
| USB breakout | (−21.2, +7.3, −8.85) | Rear right above debug shield |

A 0.5 mm rear-view ray grid sampled 11,270 points with visible surface hits
and found no coincident nearest surfaces from distinct meshes. This is a
visual occlusion check. Physical mechanical fit and native service behavior
are outside this run.

## Findings

- P2, fallback styling. The new shared silver theme rule changes Cardputer's
  dark body to a light gradient and replaces the existing Cardputer-ADV and
  CardputerZero background, border and shadow. With WebGL disabled in Chromium,
  swapping only the device-shell stylesheet to the main version restored each
  of the three finishes. Scope the rule to the C157 body.
  [device-shell.css](https://github.com/m5agent/m5stack-esp-emulator/blob/6620559c34554cbe39a38d98a34616ea262c6e4f/platform/web/device-shell.css#L405)
- P2, merge conflict. The current main comparison conflicts in the generated
  project snapshot. Regeneration in the combined scratch tree resolved the
  same conflict for both trial merges. GitHub's two current-head jobs passed.
  [project-snapshot.md](https://github.com/m5agent/m5stack-esp-emulator/blob/6620559c34554cbe39a38d98a34616ea262c6e4f/docs/project-snapshot.md#L191)
- P3, visual fidelity. The rear PCB reconstruction omits the pair of
  Stamp-P4X expansion sockets visible in official gallery 08. The larger
  connectors, brass inserts and exposed board are present.
  [Rear reconstruction](https://github.com/yuyun2000/m5stack-models/blob/d1abae48bf3e9507f04376b2fc4c58cdb488c9cd/src/devices/corep4x/rear.js#L75)

## Execution

Core P4X booted the archive reference with zero file uploads in each fresh
context. Touch at (239, 239) in 3D and at (240, 240) in the DOM produced
matching guest serial markers and changed the 480 × 480 output. The shell
and raw frame sequence agreed. The photo selector remained visible and disabled.
The power cap picked as passive geometry and the generic DOM button was
disabled. Neither path sent Worker input or showed a banner. Both stopped with
zero Worker and iframe targets. StickC Plus2 still sent acknowledged GPIO 35
press and release. The combined tree also produced guest frames on Tab5,
CoreS3's touch probe, Core2 and AtomS3.

Both Python suites ran 2,657 tests with 11 skips. Two LittleFS cases initially
skipped because the fixtures require an explicit dependency directory, then
passed separately on both trees. The other skips concern optional Bumble,
the local pinned compiler or the pinned UIFlow source checkout. Both Node
contract suites and platform validators passed. The first head contract run
lacked installed Playwright and passed after installing the locked dependencies.
Model checks and build passed. The legacy aggregate fails on both the model
head and base with the same CoreMatrix missing LCD error.

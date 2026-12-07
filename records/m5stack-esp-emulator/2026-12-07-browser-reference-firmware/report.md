# Browser references in the Pages export

## Cause and fix

The browser picker treated a compiled machine as a one-click target. Core P4X
had a factory image digest but no URL. Tab5's reference version differed
from the catalog. Tab5 also needed a C6 companion ZIP. CoreS3's generic
probe choice lacked a matching probe fixture in the esp32sim workbench.

The resolver now distinguishes a hash-pinned download, a local composition
from pinned sources, and an explicitly named upload fixture. The public
configuration contract runs offline in the platform suite. The Pages build
runs it against the exported files and verifies published downloads and
compositions through Chromium.

The Core P4X Arduino touch image was already available in the firmware
archive. The Tab5 companion is the original esp32sim ESP-Hosted 2.0.13 ZIP
served from a commit-pinned LFS path with cross-origin support. Its archive
branch is available independently of an archive merge.

## Reference identities

| Device or choice | Download | Download SHA-256 | Composed image SHA-256 |
| --- | --- | --- | --- |
| Core P4X touch | [Firmware archive](https://media.githubusercontent.com/media/m5agent/m5stack-firmware-archive/31f7d1dbb9e19f08ca6c4ac286d1f6e131eb2468/devices/corep4x/arduino-docs/touch/sketch.ino.merged.bin) | `ed2f533f17c3e44d41d23457c1b55c8479ea77a8c4f75de3f185f21da9e26332` | Direct |
| Tab5 v2.5.5 | [M5Burner](https://m5burner-cdn.m5stack.com/community/1/1897200000000002379/2122950087187316737/bin/2122950087187316738.bin) | `979fb10cf27af7f3211e416531c255ffeaaa3415f22c35f41fa06811149733a8` | Direct |
| Tab5 C6 companion | [Firmware archive](https://media.githubusercontent.com/media/m5agent/m5stack-firmware-archive/dfdbfc9979add686f0dfa316ff36e97b351c8be9/fixtures/tab5-esp-hosted/tab5-esp-hosted-2.0.13-c6.zip) | `73fba21169b8a518b7cc9f46681446f8a1e1b769a9084301d7501a2347b487c2` | Flash segments verified on extraction |
| CoreS3 MicroPython | [M5Burner](https://m5burner-cdn.m5stack.com/community/1/1897200000000001950/2102696305989775362/bin/2102696305989775363.bin) | `1324f12d3ddd5392f47a9eff537f9ce0b01a8e6e36d829b6bd22cdf82d2c1264` | `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49` |
| CoreS3 touch | [Firmware archive](https://media.githubusercontent.com/media/m5agent/m5stack-firmware-archive/829cfe6bc14cbdff40b1f4980a5e1ea4f130f66c/devices/cores3/arduino-docs/touch/touch.ino.merged.bin) | `a3b1a46231ade128d44c0f1394febcadcb236d86d68ab67008fc19ab4be48c27` | Direct |
| Core2 probe | [M5Burner](https://m5burner-cdn.m5stack.com/community/1/1897200000000003470/2098280227356758018/bin/2098280227356758019.bin) | `b228c0e2d877e77a8a352e917ed84f4da8ea92d15b25e28f431a2999620fe3c4` | `5d252ee60ce0f6a481b13ccdf6f911ac0c41687b888ef273dc7c455e62a5b2c2` |
| Cardputer-ADV probe | [M5Burner](https://m5burner-cdn.m5stack.com/community/1/1897200000000000936/2113079532912463874/bin/2113079532912463875.bin) | `38b308769e35fe3393bde711e67d27403c32166cf62c10951c19d684fdb38631` | `9ca3d53adf8bc81013a1062461961c27ae0450c1ee5e5b1ece6c21753818623b` |
| AtomS3 probe | [M5Burner](https://m5burner-cdn.m5stack.com/community/1/1897200000000002444/2098279922749624321/bin/2098279922749624322.bin) | `fb294c9780cfc3766fd489e164a1a04dddf54cb989adb113d098fe10cbc52075` | `1cd37f1eb26c466e4c1bae052a55a5e0be307e3b60f9762a0c8a4d36d4a81319` |
| Basic v2.7 v2.5.5 | [M5Burner](https://m5burner-cdn.m5stack.com/community/1/1897200000000000786/2122949343558189058/bin/2122949343558189059.bin) | `8a956b796c02c79d8be0918cfd546b1ffa5d5a404bb39d867668d4ffaad3dee9` | Direct |
| Chain Captain v2.5.5 | [M5Burner](https://m5burner-cdn.m5stack.com/community/1/2122581188923047937/2122961956027449345/bin/2122961956027449346.bin) | `d2e554a207dc8cac003af65d1084151760d3a84eedbd47febba3c7ef029f41c6` | Direct |

## Reproduction

Use the [Pages export workflow](https://github.com/m5agent/m5stack-esp-emulator/blob/c5628e4e07110ef5bd7b5e02b25c6c2229c4351a/.github/workflows/public-site.yml)
as the reproducible exporter recipe. The test reused the unchanged source-built
esp32sim, QEMU, LittleFS and TLS runtime assets from the published release and
regenerated the SD fixture. Serve the export under the configured prefix on an
isolated HTTP server. Verify the download and composition chain with Node 22.

```sh
M5_PUBLIC_REFERENCE_EXPORT="$EXPORT_DIR" M5_PUBLIC_REFERENCE_SITE="$SITE_URL" \
  node platform/tests/test_public_config.mjs
```

For each device in the summary open the workbench in a fresh headed Chrome
profile, select its reference, then click Run without choosing a file. Use the
workbench's raw-frame canvas and verified firmware receipt to record the run.
For Core P4X send a pointer down/up at guest pixel (160, 230) and wait for
`Touch clicked at 160, 230` and a changed framebuffer. For Tab5 wait for the
launcher and `Resp_MSGId for req[0x116] is [0x216]`. For the CoreS3 programming
default wait for `M5_UIFLOW_WORKBENCH_READY` and the Python prompt. Stop each run
and use CDP Target.getTargets to verify removal of its DedicatedWorker before
closing the browser profile.

## Scope

The summary records single-session firmware hashes, frame hashes and UART byte
counts. It contains selected behavior markers and public artifact identities.
It excludes private run locations and raw logs. Additional published firmware
hashes were verified at acquisition and composition level. Physical hardware,
the full browser guest matrix, and deployment to Pages were not run.

## Main update follow-up

PR #431 advanced the base to `b96fba5d3bcc726bc4fc648b224d33485662c5d4`.
The merge resolved its generated project snapshot conflict at
`b860e4b01db5bf603f479fd058fb4d2d79a433e3`. The rebuilt Pages manifest is
byte-identical to the tested export. All 2,282 listed assets retain their
lengths and SHA-256 values. The browser runs above remain tied to that
manifest and to the same hash-pinned firmware. See the
[follow-up execution record](evidence/main-update-summary.json).

## Tab5 archive and reference guard follow-up

The firmware archive's [PR #3](https://github.com/m5agent/m5stack-firmware-archive/pull/3)
merged the exact Tab5 C6 LFS commit into `main`. The pinned URL returned
HTTP 200 to a cross-origin GET with `Access-Control-Allow-Origin: *`, and
the browser companion loader verified the ZIP and its four flash segments.

After rebasing PR #434, the host guard rejected each independent revert of
the CoreS3 touch download, Core P4X reference row, and Tab5 version. It
passed after restoration. The Python suite ran 2657 tests with
11 skips, and the Node contracts and repository validators passed.

Virtual-device validation served an isolated static export built with
`build_public_site.py --browser-runtime <verified-runtime>`. In headed
Chromium, one Run click with zero files selected opened the Tab5 UIFlow2
launcher. The C6 log reported RPC response `0x216` to `0x116`. Stop took
the observed dedicated Worker count from one to zero via Worker.terminate.
CDP target enumeration was NOT RUN in the shared Chromium preview. The
[follow-up summary](evidence/tab5-archive-and-guard-summary.json) records the export, firmware, runtime, frame,
and screenshot hashes. The summary omits local endpoints, raw serial logs,
and browser session identifiers.

Physical hardware, other guest cases, the full Pages export byte gate,
and deployment were NOT RUN for this follow-up.

# Review and reproduction

## Classic Atom probe provenance

`9770afc305aaa3a79ed3352fa9152d5f3f572765` updated both official UIFlow2 inputs to v2.5.5. The builder reads the catalog, verifies the base SHA-256, and writes a device-prefixed `classic_atom_audio.py` as `main.py` into the 4 MiB source image. Both recomputed SHA-256 values match PR #421. [Base update](https://github.com/m5agent/m5stack-esp-emulator/commit/9770afc305aaa3a79ed3352fa9152d5f3f572765) · [Fixture builder](https://github.com/m5agent/m5stack-esp-emulator/blob/a8c9e78814e047a622771e28ffd93e7d190e53b0/platform/tests/prepare_public_esp32sim_atom_fixtures.py#L33-L48)

Run `python3 platform/tests/prepare_public_esp32sim_atom_fixtures.py --output .work/atom-fixtures` with Python 3.12 and littlefs-python 0.19.0. Export with `platform/tools/build_public_site.py` using the pinned esp32sim runtime and the Xtensa, C61 and LittleFS artifacts from run 47379634717. Set the site base to `/m5stack-esp-emulator/`. Serve the export locally and run `node platform/tests/test_public_esp32sim_board_guest.mjs atomu atom-echo` with `M5_BROWSER_SITE`, `M5_BROWSER_USE_DEFAULT=1` and `M5_CLASSIC_ATOM_FIXTURES=.work/atom-fixtures`. Run `test_public_esp32sim_corep4x_guest.mjs` with the case and the pinned firmware from its case registry.

The evidence summary retains the image, runtime and site hashes, input and LED counts, virtual microphone and speaker results, and worker cleanup. It omits raw serial, image data, local URLs and browser session identifiers.

## QEMU launch

`8ad40527e429fbf3d7595b78ce16d1c30b746995` passed `docsNetworkKind` as an unconditional own key. QEMU validates option names via `Object.keys`, so an undefined value still rejects startup. PR #421 passes the key to `PublicBrowserRuntime` when a docs launch supplied it. The current URL and adapter tests cover parsing, round-trip and fixture admission. The workbench dispatch still needs a focused regression contract. [Introducing commit](https://github.com/m5agent/m5stack-esp-emulator/commit/8ad40527e429fbf3d7595b78ce16d1c30b746995) · [Guard](https://github.com/m5agent/m5stack-esp-emulator/blob/a8c9e78814e047a622771e28ffd93e7d190e53b0/platform/web/public.js#L2075)

The failed baseline Cardputer ADV IRQ keyboard and StackChan body-touch cases timed out waiting for a running QEMU guest. Both reports showed no ready assets, no guest start and no first frame. Both had passed on the prior good run. These observations place the failures before the input assertions. Fixed-head replay is required for closure. The combined gate is blocking. [Failed baseline](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/47379634717) · [Prior good run](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46741792265)

## Qualification boundary

The hosted preview dispatch was started with `publish=false` on the PR branch. The workflow also requires the main ref for the deployment job. The hosted qualification completed successfully and GitHub marked deployment skipped. [Workflow](https://github.com/m5agent/m5stack-esp-emulator/blob/a8c9e78814e047a622771e28ffd93e7d190e53b0/.github/workflows/public-site.yml#L380)

## Follow-up results

The first Pages acceptance step passed all seven scripts (54 browser guest cases). The separate CoreMatrix stock default guest also passed. The focused combined gate passed all nine cases, including 517 Cardputer ADV IRQ checks and 41 StackChan body-touch checks. Both QEMU workbench guests started on the frozen Xtensa runtime and completed their input checks. The prior startup timeouts are consistent with the shared option rejection and did not recur. The full local combined gate passed 122/122 cases: 50 esp32sim report receipts and 72 QEMU-WASM runs.

A real CoreS3 compact embed used a test-supplied hash-matched docs network manifest. The workbench fetched it once, sent the virtual Wi-Fi configuration to the Worker before start, entered running state, preserved the network parameter in the standalone link, and reached stopped state. This check covers launch dispatch and Worker configuration.

Python 3.12 passed 2,635 tests with 11 skips after installing the CI image dependency. The four validators, 36 Node contract scripts, diff whitespace checks and PR scope check passed.

[Follow-up evidence](evidence/qualification-follow-up-summary.json) records the local full gate and hosted workflow status at readback.

GitHub passed all 50 blocking cases. Its QEMU diagnostics recorded 69 PASS and 3 FAIL. Cardputer ADV IRQ passed all 517 checks. StackChan started and passed SI12T controller binding before the observer lost the guest session. The other diagnostic failures were a StamPLC programming-boot panic and an early PaperS3 QEMU worker exit. All three paths passed locally. The scheduler records such failures without failing the release gate when esp32sim is the default for the affected device. The hosted log contained zero unsupported-QEMU-option messages.

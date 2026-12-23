# Serial restore cache documentation verification

The API guide still described clearing the previous capture on the first restored snapshot. The [merged implementation](https://github.com/m5agent/m5stack-esp-emulator/blob/49a2cabd18f7f698743dfbe9a5fed0323739d828/platform/web/serial-channel-state.js#L140) keeps the previous buffer for a same-epoch channel whose advertised size reaches or exceeds the cached cursor. The guide now describes the byte-zero replay, the complete-replay swap, cache retention if both final-page attempts fail, and the clear-and-rewind behavior on an epoch change. The snapshot update reflects five added Markdown lines. The validation ledger and nearby docs contained no equivalent stale claim.

## Reproduction

Use Python 3.12 with Pillow and littlefs-python 0.19.0 and a Node version supported by the repository. From the platform checkout, run:

```sh
PYTHONPATH=platform/tools python -m unittest discover -s platform/tests -p 'test_docs*_contract.py'
python platform/tools/project_snapshot.py --check
python platform/tools/runtime_coverage.py --check
python platform/tools/peripheral_catalog.py --check
python platform/tools/qemu_profiles.py --check
node platform/tests/test_public_session_controller.mjs
npm ci --prefix platform/tests
python platform/tools/build_public_site.py --output .work/public-ux-contract-site --base-path /showcase/
M5_PUBLIC_UI_OUT=.work/doc-serial-restore-browser node platform/tests/test_public_workbench_browser.mjs
git diff --check origin/main..HEAD
python platform/tools/check_pr_scope.py --base origin/main --head HEAD
```

The Chrome test exercised the exported workbench with a serial HTTP fixture. The serial state source and export SHA-256 both matched `52fa133889a202e879201d788dda21c000459d711fff40ccb34cc36adc7032b5`. Chrome and the fixture server closed after the run. [Check output summary](evidence/checks.summary.txt)

The [prior virtual-device validation](../2026-12-23-serial-source-view-484/followups/2026-12-23-pr493-growing-restore/report.md#virtual-device-validation) records the guest and runtime identities, serial input, restored output, and cleanup for this implementation path. Fresh virtual-device and hardware execution and the full test matrices were outside this docs-only run. Reverting the documentation commit restores the former wording and snapshot count.

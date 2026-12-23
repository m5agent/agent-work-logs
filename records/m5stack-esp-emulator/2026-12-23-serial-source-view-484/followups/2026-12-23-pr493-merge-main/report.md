# Reconcile PR #493 with main

The reviewed serial-panel head `4291cb4df443ff88387f175c32877f05e04335a2` conflicted with main at `e890e2ccd02b994c6116515f10c9901c57cb6414` because the serial work and the session ownership work had each updated the snapshot and pinned the OpenAPI source. Git merged the implementation, OpenAPI routes, and inventory coverage rows directly. The merge commit preserves both parent histories.

Regenerate the snapshot with `python3 platform/tools/project_snapshot.py --write`. Read the `info.version` value from the merged `docs/device-service.openapi.yaml` and apply `hashlib.sha256(contract.read_bytes()).hexdigest()` to those bytes. Refresh only the inventory's `contract_version` and `contract_sha256` fields. The inventory test checks both values and independently compares the complete operation set with the OpenAPI path and method headings.

The resulting OpenAPI version is `1.107.0` and its SHA-256 is `e0a81a7f0b4ad1ca6d69dcf521fd2147c340a9baca75b7abf292999805aaa04d`. The snapshot includes the combined source and documentation counts and 2,732 platform tests.

## Reproduction

Run from the merge commit with the CI Python dependencies and locked Playwright dependency available.

```sh
PYTHONPATH=platform/tools:platform/tests python3 -m unittest \
  test_device_api_sweep_inventory test_serial_channels test_device_service \
  test_tab5_device_service test_serve_api
PYTHONPATH=platform/tools:platform/tests python3 -m unittest \
  test_docs_consistency test_docs_index_contract test_docs_current_state_contract \
  test_device_api_sweep_inventory
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
for validator in runtime_coverage peripheral_catalog qemu_profiles project_snapshot; do
  python3 "platform/tools/$validator.py" --check
done
python3 platform/tools/build_public_site.py --base-path /showcase/ --output "$SITE"
M5_PUBLIC_SITE="$SITE" npm --prefix platform/tests test
npm --prefix platform/tests run test:contracts
git diff --check origin/main HEAD
python3 platform/tools/check_pr_scope.py --base e890e2ccd02b994c6116515f10c9901c57cb6414 --head HEAD
```

For virtual-device validation, run the [original Chain Captain reproduction](../../code/verify_serial_sources.py) with the firmware and runtime identified in [the native summary](evidence/chain-captain.summary.json). The runner creates a dedicated service instance, sends the bytes for `1+2` and Enter through the guest UART, reads each raw stream, checks the diagnostic and wait routes, compares the archived logs to the API and stops with retained history. The Chromium test uses a fresh static export and controlled HTTP responses. It exercises Copy and Download, incomplete responses, and capture generation changes. See the [run record](run.json) for check results and limits.

Physical hardware, browser-WASM guest execution and the full guest matrix were NOT RUN. The branch update can be superseded by a follow-up commit if a merge-specific integration regression is found.

# PR #492 session ownership review follow-up

The review identified five inconsistencies in the HTTP ownership rollout.
Worker status redaction applied to the read route alone. Workbench recovery
consulted its journal without verifying the restored session owner. Stop and
delete reached different retention checks. The observatory had no separate
administrator credential, and HTTP role selection read one header value
without checking for duplicates.

- Admitting a session while the worker is draining returns the same worker
  projection as the worker read route for that caller.
- A retained Workbench binding reserves the original session. Recovery checks
  the persisted session owner before returning an ID or a snapshot. A
  pre-ownership lease remains administrator-managed. A valid control caller
  sees a null-ID pending or released receipt, and a replay of the binding is
  rejected.
- Both session stop routes use the same deletion guard. Preview management
  checks still run before a session mutation.
- The observatory prompts for a separate administrator credential and uses it
  for observation and session reads. Preview-specific reads still use the
  workbench control credential. Authenticated operators need the separate
  administrator credential for drain, resume and cross-owner history.
- The v1 dispatcher rejects repeated Authorization headers before selecting a
  role.

## Virtual-device validation

The archived driver started an isolated native Device Service and ran the same
merged NanoC6 coexistence fixture as the first pass. The guest reported the
second-stage boot marker and four ICMP replies. A virtual BLE central connect
produced the expected UART marker, and the BLE event property was readable
through QOM. After control rotation and retirement, the caller with the new
control credential could not access the original guest.

With that foreign lease running, the control credential received HTTP 503
during worker drain. Its response reported one active lease and empty lease
details. Repeated Authorization fields returned 400. Both purge routes
returned 409 after the isolated Preview ledger was made unreadable, and the
guest remained running. Chromium opened the observatory, received 401 before
administrator sign-in, then read a real snapshot, events and the live guest
boot serial over GET. Reload kept the tab's administrator credential. The
administrator verified the evidence ZIP, stopped the guest with history
retained and observed zero remaining leases.

The original NanoC6 run and the review run have distinct evidence ZIP hashes.
The [review run summary](evidence/native-summary.json) contains the exact
firmware and runtime identity and the review ZIP digest. Raw HTTP, UART and
ZIP files remain in local ignored storage.

## Reproduction

From the candidate platform checkout, use Python 3.12.14, Node 22.14.0 and
the firmware and runtime described in the [original report](../../report.md).
Install Playwright from the platform test package. Point
`PLAYWRIGHT_CHROMIUM_EXECUTABLE` at the Chromium installation when needed.

```sh
export OBS_CHECK_PLAYWRIGHT="$PWD/platform/tests/node_modules/playwright/index.mjs"
python "$FOLLOWUP/code/native-check.py" --runtime "$RUNTIME_DIR" \
  --firmware "$MERGED_IMAGE" --browser-check "$FOLLOWUP/code/browser-check.mjs" \
  --output .work/session-ownership-review

PYTHONPATH=platform/tools python -m unittest discover -v -b -s platform/tests -p 'test_*.py'
PYTHONPATH=platform/tools:platform/tests python -m unittest -v -b \
  test_device_service.DeviceServiceHttpTests test_preview_http test_observation_store \
  test_serve_api test_device_api_sweep_inventory test_docs_current_state_contract \
  test_docs_index_contract test_docs_network_worker_contract test_public_qemu_profiles test_public_site
npm run --prefix platform/tests test:contracts
python tests/uiflow2/api_sweep/run_isolated_control.py --execute --out-dir .work/isolated-control-review
python tests/uiflow2/api_sweep/run_device_api.py --execute --api "$M5_API_URL" \
  --token-file "$M5_TOKEN_FILE" --session-admin-token-file "$M5_SESSION_ADMIN_TOKEN_FILE" \
  --out-dir .work/http-sweep-review
for validator in runtime_coverage peripheral_catalog qemu_profiles project_snapshot; do
  python "platform/tools/$validator.py" --check || exit
done
git diff --check
python platform/tools/check_pr_scope.py --base origin/main --head HEAD
```

The final Python run reported `Ran 2729 tests in 436.254s`
and `OK (skipped=11)`. The affected HTTP, browser and docs checks
reported `Ran 141 tests in 23.411s` and
`OK`. The HTTP sweep passed 134 cases and the isolated control sweep passed
40 cases. Both sweeps allocated zero guests. The four validators, Node
contracts and PR scope check passed.

The first focused admission regression encountered an unavailable backend
before reaching the drain check. Its corrected fixture supplies an inert,
ready backend. The first full run reported seven failures. The OpenAPI digest and Preview
route test were updated to match the new contract. Four browser contract
failures came from the Python suite passing a module flag removed in Node 26.
The final full run used Node 22.14.0. The first NanoC6 attempt finished its
guest checks but failed while encoding the summary because a request client
shadowed the serial marker. The replay with the corrected runner produced the
archived summary.

The Workbench upgrade cases reconstruct retained v1 and v2 journals with
ownerless session records and prove the HTTP policy against a fresh service
instance. Live cross-version guest reattachment, the full multi-device
observatory and guest matrices, browser WASM and physical hardware were
**NOT RUN**.

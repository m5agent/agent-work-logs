# Live UIFlow2 push-download consent on Chain Captain

The MQTT broker can deliver push instructions containing a download URL. The
candidate now requires a separate, live consent action for that download host.
The service binds the action to the credential that created the running session
and to the measured official UIFlow2 cloud grant. It resolves the download host
when enabled, within the slots left by existing broker rules. The runtime checks
the exact name in the initial TLS ClientHello after a guest DNS answer for that
destination. Disabling removes the pins and closes the matching in-flight
connections. The guest can retain the simulated address for its 60-second TTL.
The Workbench gives a retry instruction.

## Accepted residual risk

The earlier independent probe classified OSS bucket isolation as
`NOT_ENFORCED`. OSS returned HTTP 404 `NoSuchBucket` for a different bucket
on the authorized TLS endpoint. HTTP Host determines bucket routing inside TLS.
While enabled, the session can potentially reach other public storage buckets in
the same region. The Workbench describes this before consent. The session starts
with the grant off, and each acknowledged change is timestamped in the audit.
The independent cross-bucket probe was prior evidence.

## Reproduction

1. Use the pinned runtime and its service-control patch from the platform head.
   Install the ROM matching the runtime identity and start an isolated Device
   Service with a Bearer credential. Import the official Chain Captain v2.5.5
   image from the catalog, then start a native `uiflow-live` session with
   the imported image as its base. Compare firmware, ROM and runtime identities
   to [run.json](run.json).
2. Submit [the guest probe](code/guest_probe.py) to
   `POST /api/v1/sessions/{id}/program` with `timeout_seconds=30`. Set
   `PHASE = "OFF"` and `FALLBACK = None` before the script. Record the
   simulated address in `PUSH_DNS`. Match the next run to the previous
   `program.execution_id` in `expected_execution_id`.
3. Read the session from the Workbench as the owner and observe the default-off
   switch, disclosure and denial action. Check the owner requirement with a
   different valid service credential. Use the creating credential to send
   `{"enabled":true}` to `POST /api/v1/sessions/{id}/uiflow-push-download`.
4. Repeat the probe with `PHASE = "ON"` and `FALLBACK` set to the observed
   simulated address until the guest DNS cache expires. Compare the anonymous
   `HEAD /` receipt and the denied connection controls with the audit.
5. Send `{"enabled":false}` to the same API. Run `PHASE = "DISABLED"` in the
   same guest and confirm that the previously resolved address now receives a
   tuple denial. Export the evidence ZIP and stop with `purge=0`.
6. Start a fresh session and run `PHASE = "NEW"`. Verify the default-off state,
   export its evidence ZIP, and stop with `purge=0`.

## Evidence and limits

The test used the guest's UART program interface, original UIFlow2 application
sectors, and real runtime DNS and TCP transport. The guest observed HTTP
403 Forbidden and the audit recorded `allowlisted_sni` with `sni: matched`.
The broker recorded `allowlisted_tuple`. The sibling DNS name, different
ClientHello name, and cached address after disabling were denied. The owner
changed policy twice in one guest process. A different valid service credential received HTTP 403 from the consent API.

The first attempt stopped the guest after the smoke harness read the execution ID
from the wrong level of the response. The second attempt reached the denial hint
and stopped after the mobile screenshot harness reported a subpixel vertical
clipping error. The final capture centered the hint and switch together. At
1440 × 900 and 390 × 844, the measured document width equaled the viewport
width. Raw screenshots and ZIPs remain in local evidence storage.
The [audit summary](evidence/session-summary-redacted.json) omits guest-private
DNS addresses and identifies the ZIPs and screenshots by SHA-256.

Account-backed push, execution of a cloud-pushed program, physical hardware
and other boards are NOT RUN. The HTTP status demonstrates the HTTPS transport
to the download endpoint. The runtime and platform heads remain separate PR
branches. To withdraw an active grant, turn the switch off or stop the session.

## Gates

The first platform suite identified the missing API sweep plan and three startup admission expectations.
The initial browser export used a prefix that differed from the test server. The feature-specific browser
assertion also needed to account for the fixture's service URL mount. The narrow rerun exposed a mocked
session missing the native launch feature receipt. Those test and fixture corrections left the replayed
Device Service and Workbench sources identical to the final platform head.

- Rust release workspace build, native and WASM Clippy with warnings denied,
  and release workspace tests passed. The workspace ran 2,373 passing
  tests with 0 ignored after applying the CI external fixture filter.
- Python 3.12.14 platform suite ran 2,719 tests with
  11 skips. All four catalog, coverage, profile and snapshot
  validators passed.
- Node 22.23.5 contracts and Workbench browser contracts passed.
- Both source diffs and platform PR scope passed.

The runtime gates used `CARGO_BUILD_JOBS=4` and the pinned mask ROMs.

```sh
cargo build --release --workspace
cargo clippy --workspace --all-targets -- -D warnings
cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings
cargo test --release --workspace -- --include-ignored --skip external_
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
npm run --prefix platform/tests test:contracts
npm run --prefix platform/tests test
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
```

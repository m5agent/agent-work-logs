# Reboot behavior of the UIFlow2 download switch

The review asked for consistent consent when a guest reboot races a control
request. Consent belongs to the running Device Service session. The runtime
retains the rule over guest reboot, clears the old guest DNS association, and
requires a fresh lookup. It reports the new boot generation and whether consent
was retained. A request bearing a stale generation cannot change the grant.
Device Service observes the ordered runtime messages before admitting a success
reply. It retries once after a stale-generation reply, using the current
generation. The session ends consent on stop, measured executable Flash
modification, or explicit disable.

Both session detail and collection GETs return the switch state only to the
creating credential. OpenAPI includes 413 for a request body over 512 bytes and
502 for an invalid runtime acknowledgement. The runtime lock follows the
runtime PR commit for this review round.

## Reproduction

1. Use the official Chain Captain UIFlow2 v2.5.5 artifact from the device catalog.
   Import it into a dedicated Device Service and start a native `uiflow-live`
   session from the measured base. See [run.json](run.json) for the identities.
2. Use the creating credential to enable downloads. Run the
   [guest probe](code/guest_probe.py) through the
   existing UART program API until the simulated DNS answer expires. Retain the
   anonymous HTTPS HEAD result and the `allowlisted_sni` audit.
3. Run [the reset program](code/reset_guest.py) with the previous execution ID as
   the compare-and-swap token. Observe current session state and a fresh UART
   REPL readiness marker after the reset. Submit the HEAD probe with the reset
   execution ID. Capture the new DNS answer and HTTPS status.
4. Disable with the creating credential and attempt a new HTTPS HEAD.
   Export the audit ZIP, validate CRC and stop with `purge=0`.

The first reboot replay showed that the generation advanced with consent still
enabled. Its post-reboot probe reached the UART before the bootstrap marker and
timed out. The repeat waited for fresh REPL readiness before issuing the program.
The first focused suite also caught a malformed mock context in the new
owner-projection test. The first full suite exposed a stale detail-route
mock that omitted the projection. The corrected fixtures passed on rerun. The product
source used in the successful guest replay matches the delivered head.
Raw guest serial, ZIPs and state stay in local ignored storage.

Account-backed push, execution of a cloud-pushed program, and physical hardware
are NOT RUN.

## Result

Generation 0 advanced to 2 in the same
session with consent enabled. The guest received HTTP 403 Forbidden for the
anonymous HEAD before and after reboot. Both TLS policy events were
`allowlisted_sni`, and the reboot events retained `enabled: true`.
The first new connection after explicit disable was denied at the TCP gate.
The session collection and detail withheld the switch state from a second valid
credential. Both evidence ZIPs passed CRC. Both sessions stopped with
`purge=0`, and the isolated listener was closed. The [redacted audit](evidence/reboot-session-summary-redacted.json)
preserves the decision and consent timestamps plus the original ZIP hashes.

## Gates

Rust release build, native and WASM Clippy, and 2,374 workspace tests
passed. The full Python suite ran 2,720 tests with 11
skips. Node 22 contracts, the 35 Workbench browser checks, the four
validators, both repository diffs, and the platform scope check passed.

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

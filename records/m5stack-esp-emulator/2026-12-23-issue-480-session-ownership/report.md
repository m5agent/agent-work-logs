# Device Service session ownership for issue #480

The service previously authenticated ordinary session routes with a control
credential shared across the service. Rotation did not distinguish callers
presenting the original credential from callers presenting its replacement.
The implementation now binds the session to the creating credential. Its digest
is stored with private session metadata and used on later requests, including
after restart.

The owner can access ordinary session reads and lifecycle operations. Another
valid control credential receives 404 for a foreign ID. The scoped administrator
can operate across owners, within runtime permissions and retention rules.
An authenticated service exposes records without an owner to this administrator
through ordinary routes. Reviewer recovery requires ownership of a bound session,
and workbench recovery retains its null-ID pending and released responses.

## Execution

Use the pinned runtime installation and a merged NanoC6
`bleprph_wifi_coex` fixture. The build recipe is documented in the
[platform fixture README](https://github.com/m5agent/m5stack-esp-emulator/blob/26cb56bd5fe16a9c5807833ecaf96690a550720d/tests/firmware/c6_coex/README.md).
The replay used a later build of that fixture. Its merged image digest is recorded
in the run summary and differs from the historical receipt.

From the platform commit shown in the record, run the archived driver:

```sh
python3 "$RECORD_DIR/code/check.py" --runtime "$RUNTIME_DIR" --firmware "$MERGED_IMAGE" --output .work/session-ownership
```

The runner uses an ephemeral loopback port and generated credentials. It sends
`SIGHUP` after changing the current and previous credential files. Guest evidence
includes a second-stage boot marker, four ICMP replies on the restricted virtual
AP, a QOM BLE event read and the UART marker following virtual central connect.
The administrator checks the evidence ZIP and stops with `purge=0`.

Two preliminary replays exposed setup errors. One omitted the fixture AP
passphrase. The other expected a separator in the UART ping summary. The
successful replay corrected both inputs without changing the service behavior.
The raw trace includes session identifiers and is held locally. The published
summary preserves the artifact digest, byte count, status codes and lease counts.

## Verification

| Layer | Result | Evidence |
| --- | --- | --- |
| Transport | PASS | Authenticated owner and administrator read responses, foreign 404, retired 401 |
| Device response | PASS | Isolated NanoC6 boot, UART and QOM |
| Data behavior | PASS | Four ICMP replies and accepted BLE input followed by guest confirmation |
| Lifecycle | PASS | One active lease before denied requests, zero after administrator stop |
| Physical hardware and browser WASM | NOT RUN | Changed path is the native Device Service authorization layer |
| Full guest matrix | NOT RUN | Single same-path guest replay plus platform regression tests |

The isolated service was shut down and its generated credential files were
removed. No production service change was part of the validation.

## Platform regression checks

The Device Service module suite ran 482 tests successfully in Python 3.12.14
with the filesystem verifier and image decoder installed. The ownership and
HTTP route tests passed 31 checks. The adjacent frame, observatory, Preview and
documentation contracts passed 53 checks. The runtime coverage, peripheral
catalog, QEMU profile and project snapshot validators passed.

```sh
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_device_service*.py'
PYTHONPATH=platform/tools:platform/tests python3 -m unittest test_frame_presentation test_observation_store test_preview_http test_docs_current_state_contract
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
```

# Issue 422 reproduction and acceptance

Device Service replaced the firmware record digest with the merged upload digest whenever native Flash capacity differed from the legacy profile. Basic v2.7 expands from 4 MiB to 16 MiB. The change restricts the source fallback to smaller boards and preserves the firmware record digest on expansion. The schema-1 ZIP and its existing digest fields remain compatible.

## Reproduction

Use the exact AD Arcade v1.10.1 BIN listed in issue #422. Bootstrap the pinned native runtime with `python3 scripts/bootstrap-esp32sim-runtime.py --with-classic --rom-dir <ROM directory>`. In a dedicated Device Service using `--max-program-revisions 4096`, upload the BIN to `/api/v1/artifacts`, create merged firmware for `basic-v27` in `/api/v1/firmware`, then create a session for that firmware with runtime `esp32sim` and `storage: null`.

Wait for `running` and fetch `/api/v1/sessions/{id}/evidence?include=manifest,serial,frames,logs,qom`. Call the unchanged review service function `validate_bundle(zip_bytes, session_id, firmware_record["sha256"], ["manifest", "serial", "frames", "logs", "qom"], require_frame=True, require_serial=True)` offline. Stop the session with `purge=0`.

## Observations

Both virtual runs delivered an application UART banner and a PNG. The 16 MiB Flash SHA was identical. The original ZIP failed with the firmware record SHA and passed with the upload SHA. The fixed ZIP passed with the firmware record SHA. See the [execution record](run.json) for source, runtime and byte identities. Session IDs are represented by SHA-256 and ZIP contents remain private.

Evidence class is virtual-device validation. Physical hardware, application input, symbolized crash diagnosis and a full firmware review were NOT RUN. The fix can be reverted as one host commit.

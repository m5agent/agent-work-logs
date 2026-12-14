# Chain Captain denial and Workbench verification

On 2026-12-14 independent review reported HTTP 404 with OSS error `NoSuchBucket` identifying a different bucket on a TLS connection to the download endpoint. The reviewer verified TLS through a local proxy. The earlier matching-host control produced HTTP 403 `AccessDenied`. The vendor documents bucket selection by HTTP Host. [Alibaba OSS routing documentation](https://www.alibabacloud.com/help/en/oss/user-guide/cdn-acceleration).

Device Service publishes a read-only hint flag for an admitted native session with serial-read permission. The runtime classifies TCP decisions by tuple and records the newest address-to-DNS association first. Workbench and Sessions render the flag in the existing status region as “UIFlow 推送下载被拦截”. The OSS rule is disabled.

## Virtual-device validation

Start stock Chain Captain v2.5.5 using the normal image. Confirm an allowed TCP 1883 MQTT attempt in the session audit. Start a live-programming session from the same official base, attach Workbench and execute [the guest probe](code/guest_probe.py) through the same-guest program endpoint. The probe queries the download address, receives the simulator fallback and sees `OSError(104,)` from port 443. The audit reports `tuple_not_allowlisted`. Check that a previously absent hint appears while the session is running. Capture 1440 × 900 and 390 × 844 and verify document scroll width equals client width in both. Export both session evidence ZIPs before stopping with `purge=0`.

The first run reported the expected denial but failed to show the hint. The simulator fallback also had a recent NTP association. The updated classifier uses the most recent DNS association and passed the repeat guest and Workbench check. That association supports a diagnostic hint. It supplies no extra evidence of HTTP authority.

The [bounded evidence](evidence/validation-summary.json) omits session identifiers and addresses. Screenshots and full session exports are retained as local evidence. Their SHA-256 digests link the measured output to this run.

## Gates

Python 3.12.14 ran 2,718 platform tests with 11 skips using
`PYTHONPATH=platform/tools python -m unittest discover -s platform/tests -p 'test_*.py'`.
The four platform validators (`runtime_coverage.py`, `peripheral_catalog.py`,
`qemu_profiles.py`, `project_snapshot.py`) passed with `--check`. Node 22.23.5 passed
`npm run --prefix platform/tests test:contracts`. The branch passed `git diff --check`
and `python platform/tools/check_pr_scope.py --base origin/main --head HEAD`.
The targeted runner also passed 72 esp32sim platform tests and the cloud status contract.

## Limits and rollback

The guest probe stopped at the TCP policy decision. An HTTP response from the disabled path, next-push DNS caching, an account-backed push, and physical hardware were NOT RUN. The simulator advertises a 60-second TTL. The runtime head and lock are identical to the prior review. Revert the platform follow-up commit to remove the hint and its API field.

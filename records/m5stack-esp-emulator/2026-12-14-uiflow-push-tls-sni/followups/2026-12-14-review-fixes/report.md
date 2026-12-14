# Review Follow-up for UIFlow2 Cloud Egress

## Grant capacity

The launcher shares a 32-entry budget between resolved grants and unresolved names. It places
direct grants first and accounts for each unresolved name. In the 12-broker-A and 9-OSS-A
case it retains 24 MQTT and WebREPL grants and 8 OSS grants. It records
`grant_budget_truncated` for OSS. In the 32-broker-grant case it retains all 32 and
records `grant_budget_exhausted` for the omitted OSS rule. With capacity left, a failed DNS
lookup still gets a bare-name NXDOMAIN entry.

The runtime counts pending and established TLS SNI flows against six of its eight slots. It
responds to additional scoped SYNs with a reset and an `sni_capacity` audit event. The
scripted transport admitted both direct broker ports while the SNI quota was exhausted. The
ClientHello parser rejects legacy ESNI `0xffce` with the existing `sni_encrypted` decision.

## OSS control

The single anonymous host-side GET at 2026-12-14T02:23:03Z used
`m5stack-cloud-project.oss-cn-shenzhen.aliyuncs.com` for both TLS SNI and HTTP Host. OSS returned HTTP 403 with XML
`Code=AccessDenied`. The request targeted an unprivileged test object key.
The [Alibaba Cloud OSS API reference](https://www.alibabacloud.com/help/en/oss/developer-reference/overview-24)
describes the HTTP Host as the bucket domain. The
[OSS CDN reference](https://www.alibabacloud.com/help/en/oss/user-guide/cdn-acceleration)
describes HTTP Host-based bucket routing separately from the TLS name used for certificates.
The control and the documentation leave SNI/HTTP Host agreement unverified. The checked-in OSS
entry is disabled. Live cross-bucket mismatch cases are NOT RUN.

## Virtual-device validation

The isolated Device Service imported the [official Chain Captain image](https://github.com/m5agent/m5stack-esp-emulator/blob/6e3345721f261618810bec8496b90b23223fa08e/devices/esp32-s3/chain-captain/firmware.json)
and retained an `allowlisted_tuple` decision for MQTT 1883 on stock boot.
The independent `uiflow-live` session used the same measured official base
`8b8555186cd4051eefb87859c5f6ab97813a3ef114295911e62af5bac723c4cb` and runtime binary
`c94db0d81f006f241924c8df57dd88de36f85d7021c8191ead84bb6f57667287`. Its [guest program](code/guest_probe.py) received the simulated
DNS address for the disabled OSS host and errno 104 on TCP 443. The matching audit event was
`tuple_not_allowlisted`. Both sessions exported evidence, stopped with `purge=0` and released
their active leases. The isolated server exited. The [summary](evidence/validation-summary.json)
identifies both original ZIPs and preserves the bounded audit rows.

## Gates

- Rust native and WASM Clippy passed. The workspace release test command with
  `--include-ignored --skip external_` passed 2371 tests with four build jobs.
- Python 3.12.14 with Node 22.23.5 passed 72 focused runtime-policy tests,
  42 UIFlow service tests and the full 2717-test suite with 11 skips.
- The runtime coverage, peripheral catalog, QEMU profile and project snapshot validators passed.
  Both diffs and the platform PR scope passed.
- The first focused Rust build caught an audit test that called a private reporter. The test was
  moved through the existing VirtualNet audit path before the revised gates.

Account-backed push, cross-bucket mismatch requests and hardware are NOT RUN.
The runtime lock stays at the PR head pending the maintainer's milestone tag.

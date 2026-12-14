# Chain Captain push-download transport report

## Background

The earlier official-image session logged three TCP 443 denials at guest times 94.5, 95.0 and 95.5 seconds.
The MQTT-delivered URL named `m5stack-cloud-project.oss-cn-shenzhen.aliyuncs.com`. The firmware reported `URLPush ... failed err_code=-16`
after receiving the simulated DNS address and a TCP reset.

Endpoint provenance is “observed vendor push-download endpoint delivered by the official UIFlow2 cloud over the allowlisted MQTT channel; bucket name m5stack-cloud-project; M5Stack ownership inferred, not independently verified.”

## Implementation

The platform uses the listed host and port only after the official-image and executable Flash checks.
The existing DoH resolver pins public routed IPv4 answers for this session. The emulator records that
the guest received the pinned A answer. Its NAT accepts the guest TCP handshake locally, then waits
for a complete ClientHello with an exact, case-insensitive name. It checks within 5 seconds and 5840
bytes. The host socket opens after admission and the original stream continues through the relay.
The check covers the first TLS handshake name. HTTP authority inside the encrypted stream is handled
by the server. See the [runtime source](https://github.com/m5agent/esp32sim/tree/cd2f488fe330289b8b7304c8a04d43da1fb08983) and [platform source](https://github.com/m5agent/m5stack-esp-emulator/tree/837747959f3f7e892dc7e5e0aaeeb8d942deb6f7).

## Execution

1. Fetch Chain Captain v2.5.5 from the M5Burner URL listed in the [device manifest](https://github.com/m5agent/m5stack-esp-emulator/blob/837747959f3f7e892dc7e5e0aaeeb8d942deb6f7/devices/esp32-s3/chain-captain/firmware.json).
   Upload it to an isolated, authenticated Device Service, and call `POST /api/v1/firmware/import`
   for `chain-captain`. The download SHA-256 is `d2e554a207dc8cac003af65d1084151760d3a84eedbd47febba3c7ef029f41c6` and the normalized Flash
   SHA-256 is `8b8555186cd4051eefb87859c5f6ab97813a3ef114295911e62af5bac723c4cb`.
2. Start a native Chain Captain session on that imported image with default networking. Collect
   `/network`, `/events` and an evidence ZIP. The stock session recorded an allowed MQTT TCP 1883
   decision and produced a frame. Stop with `purge=0`.
3. Create a second session with `program_mode=uiflow-live`, the imported `base_firmware_id`,
   `expected_base_sha256` equal to the normalized SHA, and default networking. This path prepares
   the program filesystem. The protected executable Flash still matches the official image.
   The live firmware SHA-256 is `baa362fc71fc200df40233c900037acff0e8fa25601ac730f7bae1ca03d2928f`. Submit [the probe](code/guest_probe.py)
   to `POST /api/v1/sessions/{id}/program` with `expected_execution_id: null`.
4. Read serial and the TCP policy events. Export the ZIP and stop with `purge=0`.
   Both ZIPs passed member CRC checks, both sessions retained stopped history, mutable session Flash
   was released, active leases returned to zero, and the isolated server exited.

Both sessions used native esp32sim commit `cd2f488fe330289b8b7304c8a04d43da1fb08983`, board `m5stack-chain-captain`,
and runtime binary SHA-256 `500f1925eb4aa63bfd4d2e8e0ca30ec8602eaa14f261ee2537f0d71ec433e324`. The binary was built with the platform-pinned service patch.

| Guest input | Guest output | Policy event |
| --- | --- | --- |
| Authorized host, port 443, HEAD / | Real DNS address 120.77.167.161 and HTTP 403 | `allowlisted_sni`, `sni: matched` |
| Unlisted sibling name, port 443 | Simulated DNS address and errno 104 | `tuple_not_allowlisted` |
| Raw authorized IP and wrong SNI | errno 104 | `sni_mismatch` |
| Raw authorized IP and absent SNI | errno 104 | `sni_missing` |
| Authorized IP, port 444 | errno 104 | `tuple_not_allowlisted` |

## Gates

- Rust 1.100.1 with `CARGO_BUILD_JOBS=4`: `cargo build --release --workspace`,
  `cargo clippy --workspace --all-targets -- -D warnings` and
  `cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings` passed.
  `ESP32SIM_ROM_DIR=<pinned-roms> cargo test --release --workspace -- --include-ignored --skip external_`
  passed 2,370 tests with 38 filtered out. The WASM build, section check, Node smoke tests and
  runtime evidence privacy check passed.
- Python 3.12.14 and Node 22.23.5: `PYTHONPATH=platform/tools python -m unittest discover -s platform/tests -p 'test_*.py'`
  ran 2716 tests with 11 skips and passed. The focused esp32sim module and
  `runtime_coverage.py --check`, `peripheral_catalog.py --check`, `qemu_profiles.py --check`,
  and `project_snapshot.py --check` passed.
- `git diff --check` in both repositories and
  `python platform/tools/check_pr_scope.py --base origin/main --head HEAD` passed.
- The initial focused Rust build found an audit JSON constructor type error, which was fixed before the
  runtime commit. The initial focused platform test compared grant order against registry order.
  The assertion now checks membership, preserving the resolver's existing order.

## Remaining validation

The response verifies the guest HTTPS transport. Account-backed cloud push, object contents,
application completion, board WebREPL traffic and physical hardware are NOT RUN. Both candidates
are independently revertible. The platform runtime pin depends on the runtime change being merged
and tagged before platform integration.

# Native Port A Unit admission review follow-up

2026-12-04. The host now advertises native admission for Joystick2, NCIR2
and 4Relay on Core2 and CoreS3. On a supported native default, Unit sessions
may omit runtime. Requests that need a different runtime receive HTTP 409
with explicit selection guidance. CoreS3 Dual Kmeter rejects these
attachments before emulator startup.

Native Unit input preserves cancellation and input authorization checks.
Unknown instances return 404 and known instances return 409 for live updates.
Launch tests exercise the actual argv construction, including NCIR2 signed
hundredths-of-a-degree encoding and saturation and the 4Relay defaults.

The runtime follow-up updates the SKU comments and CLI documentation.
The host pin matches the new runtime commit. The launch argv did not change.
The six earlier same-path virtual-device runs remain in the
[original evidence](../../evidence/summary.json).

- [Runtime PR](https://github.com/m5agent/esp32sim/pull/20) · `876008c32f48cec2db68dcabd1371807d688550e`
- [Host PR](https://github.com/m5agent/m5stack-esp-emulator/pull/398) · `221b3bef542444c23441195f11e4ae297cda11d1`

The first complete host suite reported one error in the catalog-snapshot
test. That test used a QEMU-only Button Unit without specifying a runtime.
The test now explicitly requests QEMU and its original catalog-snapshot
assertions pass.

The final platform run with Node 22 reported 2629 tests, 11 skipped,
and no failures. The focused host run passed 254 tests. Native I2C tests
passed 19 with one fixture-dependent test ignored. All validators and PR
scope checks passed.

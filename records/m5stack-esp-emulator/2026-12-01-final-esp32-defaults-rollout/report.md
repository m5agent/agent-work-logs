# Final ESP32 Device Service defaults and review rollout

Virtual-device validation for host commit `429e9a33af2cb6e45b95d4069f4a8430385299f6`, rollout
`429e9a33af2cb6e45b95d4069f4a8430385299f6-final-native-defaults-20261201`.

The runtime-omitted watcher ran the exact paired firmware on sticks3, stopwatch.
Each session reported esp32sim and retained valid session, serial, controller,
frame and stopped evidence. The installed github-watch function read the 37-device
catalog. All 36 ESP32 entries advertise esp32sim as their ordinary default.
Device Service and gateway returned the same device catalog; served
browser assets matched their rollout manifest.

The Device Service and gateway cutover completed at 2026-12-01T04:24:29.169385+00:00.
The review worker cutover completed at 2026-12-01T04:24:43.195515+00:00, and the reviewed
profile went live at 2026-12-01T04:40:28.277182+00:00. Queue and worker checks
confirmed zero outstanding work before each change. The resident control plane
returned readiness after restart, and the prior stopped session history
remained readable. The live review checks used the deployed source and runtime
map against the live workers with submission disabled.

The first reviewer profile activation restored its prior configuration
after Python 3.9 rejected a union type at import. Corrected overlay
`a03924b4c88a8673bffe6940beb2b91397a8adb6` defers that annotation. Both
staged review jobs ran under the actual system Python 3.9.6 interpreter
before the profile retry.

The reviewer smoke returned SIM_VERIFIED for corematrix, stopwatch. It preserved
the original managed worker binding and process and the existing submission
settings. CoreMatrix is mapped only for startup. The dedicated StopWatch worker
admits the exact saved image and NVS in the isolated DHCP-only profile. The
restricted StickS3 provisioning lane stays on QEMU and its authenticated
cloud step remains untested.

Rollback uses the rollout's previous host launcher, gateway configuration,
review launcher, and review application and configuration backups. The reviewer
rollback drains and stops the added worker when present. The former process and
its routes are preserved. Exact deployment commands are kept with the resident
rollout rather than published. Issue #238 stays open for the saved application's
navigation and operation checks.

[Readback receipts](evidence/readbacks.json)

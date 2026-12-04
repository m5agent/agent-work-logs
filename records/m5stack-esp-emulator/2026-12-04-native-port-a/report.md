# Native Port A Unit validation

The Device Service previously rejected native esp32sim Unit attachments with
HTTP 409. The implementation admits a single Port A attachment on Core2 or
CoreS3 and binds the model to the board's SDA/SCL pair. The two emulated
controllers share the same peer if routed to those pins.

| Model | I2C address | Core2 and CoreS3 stock UIFlow2 v2.5.5 result |
| --- | --- | --- |
| Joystick2 | 0x63 | Axes (1234, 2345), button 1 |
| NCIR2 | 0x5A | Object 31.25 °C, chip 24.5 °C |
| 4Relay | 0x26 | Mode 1, channel readback (0, 1, 0, 0) after writes |

The six sessions emitted MATRIX_PASS. The runner fetched each evidence ZIP
and stopped the session with purge=0. The first test run exposed an evidence
delay because the inherited Unit state collector tried QEMU QMP. The native
session now reports host Unit state as unavailable and exposes readback in the
guest through I2C. Live fixture writes and other native Unit kinds return 409.

The initial full platform pass found an OpenAPI inventory hash mismatch and
a status-page line budget regression. Both passed focused reruns after
correction. Four browser contract failures were caused by Node 26 rejecting
a flag that the tests use. The focused browser suites passed with Node 22.

The release build, 59 narrow platform tests, and the runtime coverage,
peripheral catalog, QEMU profile, project snapshot and PR scope validators
passed. The final complete platform run reported 2625 tests, 11 skipped, and no failures or errors. Physical hardware and live rollout were outside this run.

- [Native runtime PR](https://github.com/m5agent/esp32sim/pull/20)
- [Device Service PR](https://github.com/m5agent/m5stack-esp-emulator/pull/398)
- [Reproduction commands](https://github.com/m5agent/m5stack-esp-emulator/blob/72c8627dd2dcef047107377a6d4ca54f009f4f6d/tests/uiflow2/native_port_a/README.md)

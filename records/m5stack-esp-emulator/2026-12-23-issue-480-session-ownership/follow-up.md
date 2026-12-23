# Final platform verification

- [Pull request #492](https://github.com/m5agent/m5stack-esp-emulator/pull/492)
- [Final source commit](https://github.com/m5agent/m5stack-esp-emulator/commit/36a87cb3c5bcc23ae2a5a5b6b7ebc5358b52f79c)
- [Platform and sweep summary](evidence/platform-follow-up-summary.json)

The first full platform run reported six failures and three errors. The API
version tags, existing HTTP fixtures and API sweep inventory were brought into
line with the new ownership and administrator policy. The final run reported
`Ran 2725 tests in 462.483s` and `OK (skipped=11)`.

The isolated control sweep passed 40 cases. The safe HTTP sweep
passed 134 cases and allocated no sessions. An early safe sweep
expected 400 for a malformed query on a missing session. The final sweep expects
404 for that case. The owned-session regression still checks that the same
malformed query returns 400.

The runtime implementation stayed identical between the documented NanoC6
replay and the final PR head. The replay's retained state and evidence ZIP
matched the session and firmware identities. Cleanup released the lease and
mutable Flash. Physical hardware, browser WASM and full guest matrices were
**NOT RUN**.

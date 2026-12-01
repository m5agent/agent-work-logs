# Serial browser gate after the release repair

The all-board gate ran against an export rebuilt from the merge of [PR #344](https://github.com/m5agent/m5stack-esp-emulator/pull/344). Host revision `85425b058044df54aaa11091a85ec76ab177cfbb` used esp32sim `d9b9e92bfc924aa2ac10ea540f516a3893fa96c8` and export manifest `99636a0c1ebf10fa57470dee72fb124f267f7fda1877a03c1bcb43b656e4d604`.

One browser guest ran at a time. The gate completed 122 cases with 50 required passes, 70 diagnostic passes, 2 diagnostic failures and no cases left unrun. It validated all required esp32sim receipts against the matching export, runtime, firmware and test scripts, including the dedicated CoreMatrix stock v2.5.4 proof and the ADV GPIO0 press and release after guest readiness. The frozen QEMU guests ran through independent browser, Worker and guest sessions. [Per-case hashes and outcomes](evidence.summary.json)

Frozen QEMU diagnostic failures

- `uiflow-editor/papers3/default` reported Guest panic while new UIFlow boot after hardware reset.
- `uiflow-editor/paperdiy/default` reported the browser QEMU execution thread stopped unexpectedly.

This is virtual-device validation of the candidate export. The production workflow and HTTPS readback record deployment separately.

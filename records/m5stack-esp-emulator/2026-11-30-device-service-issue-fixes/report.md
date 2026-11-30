# Native Device Service issue-fix preflight

The fork tag `m5-milestone-issue-fixes-20261130` resolves to `95c38ee42a52d3523b1e11aae1b9506383a16d39`. The hosted Device Service adapter advances the native runtime lock and preserves the configured device defaults. The overlay retains the CoreS3 UART routing guard for the optional Module LLM peer and the existing StackChan servo state hook. The opt-in `dual-kmeter` runtime variant attaches the fixture to CoreS3 MBUS I²C. [Fork tag](https://github.com/m5agent/esp32sim/tree/m5-milestone-issue-fixes-20261130)

## Virtual-device validation

Build with `python3 scripts/bootstrap-esp32sim-runtime.py --rom-dir ROM_DIR --with-classic --with-tab5`. Start an isolated Device Service with a dedicated state directory. Import the original firmware through `/api/v1/firmware/import`, create its lease, and check the reported runtime commit and binary digest. Read the framebuffer, serial and relevant QOM paths before exporting evidence and closing the lease with `purge=0`.

- CoreS3 UART2 accepted the original voice-assistant source after Module LLM attachment. The guest display showed `Hello CoreS3` and `UART peer replied`. It rejected a new utterance after detachment.
- CoreS3 Dual Kmeter displayed 23.5, −12.34 and 87.65 °C with increasing modeled I²C transaction and data-byte counters. The guest used the official example from `tests/browser-qemu/uiflow_workbench/cores3_dual_kmeter_example.py`.
- Tab5 v2.5.4 ran the issue source over the existing USB Serial/JTAG programming path. The guest reported `TAB5_UI_DRAWN 1280 720`, `TAB5_TOUCH 640 520 1`, and `TAB5_DRAW_AFTER_TOUCH 1`.
- The ADV GPIO44 QOM snapshot returned the LEDC envelope and the separate RMT fixture returned both completed transmissions. Both leases stopped with their writable Flash released.

The [preflight receipt](evidence/preflight.summary.json) binds these results to the first native build of the new fork pin. A later transport change addresses K132 lease exits seen during sustained serial output. Full issue and reviewer qualification of that build and resident deployment are pending. Hardware validation is NOT RUN.

# Native Device Service issue-fix preflight

The fork tag `m5-milestone-issue-fixes-20261130` resolves to `95c38ee42a52d3523b1e11aae1b9506383a16d39`. The hosted Device Service adapter advances the native runtime lock and preserves the configured device defaults. The overlay retains the CoreS3 UART routing guard for the optional Module LLM peer and the existing StackChan servo state hook. The opt-in `dual-kmeter` runtime variant attaches the fixture to CoreS3 MBUS I²C. [Fork tag](https://github.com/m5agent/esp32sim/tree/m5-milestone-issue-fixes-20261130)

## Virtual-device validation

Build with `python3 scripts/bootstrap-esp32sim-runtime.py --rom-dir ROM_DIR --with-classic --with-tab5`. Start an isolated Device Service with a dedicated state directory. Import the original firmware through `/api/v1/firmware/import`, create its lease, and check the reported runtime commit and binary digest. Read the framebuffer, serial and relevant QOM paths before exporting evidence and closing the lease with `purge=0`.

- CoreS3 UART2 accepted the original voice-assistant source after Module LLM attachment. The guest display showed `Hello CoreS3` and `UART peer replied`. It rejected a new utterance after detachment.
- CoreS3 Dual Kmeter displayed 23.5, −12.34 and 87.65 °C with increasing modeled I²C transaction and data-byte counters. The guest used the official example from `tests/browser-qemu/uiflow_workbench/cores3_dual_kmeter_example.py`.
- Tab5 v2.5.4 ran the issue source over the existing USB Serial/JTAG programming path. The guest reported `TAB5_UI_DRAWN 1280 720`, `TAB5_TOUCH 640 520 1`, and `TAB5_DRAW_AFTER_TOUCH 1`.
- The ADV GPIO44 QOM snapshot returned the LEDC envelope and the separate RMT fixture returned both completed transmissions. Both leases stopped with their writable Flash released.

The [preflight receipt](evidence/preflight.summary.json) binds these results to the first native build of the new fork pin. A later transport change addresses K132 lease exits seen during sustained serial output. The later release results below preserve the initial observations. Hardware validation is NOT RUN.

## Merged rollout

PR #308 merged as `c002797171bb35accf785787efffe4390c679859`. The approved PR tree and merged tree matched.
The pinned fork produced native executable SHA-256 `d0d331bcbbfa087c3a0ed8b796e9cf16e1b8cf0d33e56d4fab7457491b582a53`
and P4 executable SHA-256 `06c3d9c9743dc64a92bc81cfa4af4c2baff017d09124250a1051a1854ca280b8`.
Python 3.12 passed 2,601 tests with 11 skipped. Node contracts, catalog, profile, coverage,
snapshot, scope and whitespace gates passed. GitHub reported two successful checks.
[PR #308](https://github.com/m5agent/m5stack-esp-emulator/pull/308)

The reliable native control stream now paces guest output while retaining its socket deadline.
Before this change, both K132 guests rendered and detected board 14 but exited during sustained
serial traffic. With the updated transport, both original Adversary versions remained running
for 120 seconds and stopped normally after evidence export.

The isolated and resident issue suites passed 16 cases each. The original StopWatch v2.5.3
and v2.5.5 images each rendered the home view, accepted button A and changed brightness after
touch. The unchanged defaults comprise 24 esp32sim boards, 11 QEMU boards and the separate
CardputerZero external Linux profile. Tab5 retains its firmware-specific esp32sim selection.
The live Maker Fighter title appeared in the eight-second capture before the first report.
The initial evidence checker searched from ten seconds and missed that title. Rereading the
same captured sequence confirmed the title, joystick reports and player-selection screen.
[Issue receipts](evidence/issue-replays.summary.json) · [Defaults](evidence/default-runtime.summary.json)

## Reviewer replay

The old and new packages returned equal verdicts for the saved display, audio, gesture,
Core2 transition and explicit input cases. Display, audio and gesture passed. The Core2 transition
and explicit input cases returned the same partial reasons. The CoreS3 joystick Unit replay
passed on the candidate. The resident saved-display smoke returned SIM_VERIFIED through QEMU
with submission disabled.

The original SD images are NOT RECOVERABLE. The retained recipes did not preserve their original
directory timestamps and all encoding and FAT metadata. Two builds of each replacement matched
each other. The 524 Hz MP3 and the three documented StarDict entries were carried on deterministic
FAT32+MBR images. The rebuild used Python 3.12.14, PyFatFS 1.1.0, setuptools
80.10.2 and FFmpeg 9.0.2 with fixed FAT timestamps. Both releases returned the same partial SD-read results using the same
replacement bytes. They rendered the same offline CardputerDict definition frame. The pinned
pronunciation request returned HTTP 400 on each release for the replacement seed. Actual
pronunciation playback with the original pinned image is NOT RUN.
[Reviewer comparison](evidence/reviewer-parity.summary.json) · [Seed evidence](evidence/seed-reconstruction.summary.json) · [Rebuild script](code/rebuild-sd.py)

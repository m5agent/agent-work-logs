# Atom S3 headless reviewer qualification

The existing reviewer expects a nonblack framebuffer or configured serial
readiness markers. The esp32sim profiles advertise no framebuffer for the five
Atom boards, and the original startup jobs supplied no serial markers. The
flag-on QEMU comparator also returned SIM_PARTIAL on all five exact images.
Atom EchoS3R, CAM and M12 in that lane advertised a framebuffer. AtomS3 Lite
and AtomS3U had no framebuffer and required explicit serial markers.
[Qualification basis](https://github.com/m5agent/agent-work-logs/blob/1559b2d3c3c88000765a844b0b4faca8f506d9c7/records/m5stack-esp-emulator/2026-11-30-esp32sim-final-device-defaults/report.md)

The reviewer now matches exact firmware and session identity for these
headless startup probes. A real GPIO41 tap must yield fresh, ordered press
and release lines to satisfy the button check. That receipt also supplies
the BtnA interaction result. CAM and M12 produce the camera initialization
marker, while the reviewer still needs same-guest HTTP video evidence for
a full verdict. The 60-second observation and crash checks remain in effect.
[Service candidate integration](https://github.com/m5agent/m5stack-esp-emulator/tree/f42533fdf6f6b0e79f9c4621fcd45ad6b0390dc5/platform/tools/review_profiles)

Both trials of the five startup jobs tied or exceeded QEMU. EchoS3R and
AtomS3U reached SIM_VERIFIED on esp32sim. The archived Lite image and
both camera jobs remained SIM_PARTIAL. The separate corrected Lite
fixture reached SIM_VERIFIED on esp32sim in both trials. All QEMU
verdicts were SIM_PARTIAL. QEMU CAM produced a LoadProhibited serial
fault on one measured trial, and its evidence ZIP request returned
HTTP 500. That row retains the serial SHA-256 and the crash verdict.
The other trial retained a valid ZIP. The staged reviewer passed 375
unit tests. The four Device Service validators passed. The full platform
suite passed on the clean candidate checkout with Python 3.12 and Node 22
(2,601 tests, 11 skipped). The earlier run from the runtime worktree
exposed stale generated documentation, Node flag errors and a Tab5 test
that depended on installed runtime assets. The clean run included the
regenerated project snapshot.

## AtomS3 Lite firmware control

The archived Arduino sketch enters its `M5Unified::update()` GPIO41 poll with
board ID 137. A breakpoint on the press branch reached the call to
`Print::println` following an injected GPIO41 low. The matched ELF shows
`HWCDC::write` returning early if its TX buffer is absent. The sketch calls
`AtomS3.begin()` and omits `Serial.begin()`. Add `Serial.begin(115200)` in
setup to initialize the USB Serial/JTAG transport. Retain the original BIN
as a negative control. A rebuild without that one line on the same
toolchain also produced no markers. The corrected fixture emitted both
edges on esp32sim. The plain QEMU session exposes UART0 alone for this
board, so the USB markers were unavailable in that comparator.
[Archived original source and firmware identities](https://github.com/m5agent/m5stack-firmware-archive/tree/main/devices/atoms3-lite/arduino-docs/button)

## Reproduction

1. Apply the candidate reviewer diff on its documented reviewer commit and
   start the Device Service from candidate commit
   `88501ebbb38f240aec482dd28219db2ce1df0be1` with isolated state and the
   pinned runtime manifest. Set the reviewer flag on and disable submission
   and automatic submission.
2. For each run, initialize a fresh reviewer store. Seed a saved snapshot
   with the exact Arduino merged image and its SHA-256 and length. Set the
   corresponding Burner device code, use neutral fixture metadata, and set
   an empty validation object. Use a button claim for the corrected Lite
   fixture. Execute the regular `Reviewer.run` pipeline with the selected
   device's `startup` map entry set to QEMU or esp32sim. Run two independent
   trials per image and runtime. The runner collects normal artifacts and
   checks the returned firmware identity, ZIP CRC, terminal session state
   and zero submissions.
3. For the separate Lite transport control, register the original, the
   same-toolchain no-init build and the corrected build. Wait for the boot
   log and issue GPIO41 down and up through the device's key A control.
   Look for `Pressed` and `Released` in the advertised serial channels,
   request the evidence ZIP, and stop with `purge=0`.
4. Replay the corrected and original sources independently. The corrected
   control uses Arduino CLI 1.6.0, Arduino-ESP32 3.3.13, M5AtomS3 1.0.2 and
   FastLED 3.10.10 with the archive's pinned M5Unified and M5GFX. Target
   ESP32-S3, 8 MiB flash, no PSRAM, with USB Serial/JTAG CDC at boot. The
   candidate integration README has the exact build invocation and source
   patch.

The receipt omits session identifiers, host paths and local configuration.
It retains image, runtime and evidence ZIP hashes, observed verdicts,
guest markers and session cleanup. All results are virtual-device validation.
Physical behavior and HTTP camera streaming through the reviewer were not run.
[Replay summary](evidence/replay.summary.json)

# Core P4X resident simulator service repair

- Date: `2026-12-05`
- Result: `PASS` for service repair and virtual-device checks; `PARTIAL` for Tab5 native DSI frame content
- Work type: `service_debug`
- Source: `m5stack-esp-emulator @ 237f4c2916a89ad88c16e109a0ebafdb477a3a67`; `esp32sim @ 28f532aa4a137dc37cabb4912bb3ffac7f52d023`
- Environment: macOS arm64 host, native Device Service release, isolated agent-owned instance; no physical hardware

## Conclusion

A release cutover left three resident simulator services running the new release, but a disk cleanup
had deleted two older rollout directories that their launchers still referenced. The primary
service therefore had no runnable QEMU fallback, the reviewer service had no Tab5 DSI assets, and the
documented rollback path pointed at the same missing files. The primary service was also started
directly by the cutover script and had no launchd job to recover it.

The frozen QEMU, ROM, Tab5 DSI, WASM and Python runtime assets were restored from older rollouts with
identical SHA-256 values, installed into the new rollout, and hash-verified. All four launchers now
reference the self-contained rollout. The primary service gained a launchd job with a raised file
descriptor limit. Rollback now verifies every referenced path, service health and reviewer idleness
before it will run. On an isolated instance, CoreS3 QEMU, Core P4X esp32sim and Tab5 esp32sim all
booted and produced non-uniform frames. Tab5 native DSI broke down to P4/C6 boot, DSI frame reception
and a REPL, but the available UIFlow2 image did not draw, so its frame was black.

## Key evidence

- Pinned asset hashes: `evidence/runtime-assets-pinned.json`
- Isolated case results, frame hashes and session IDs: `evidence/isolated-functional-summary.json`
- Core P4X display frame hash matched the earlier staged-release record.
- Tab5 native DSI delivered a valid 1280x720 frame; all pixels were black because the image reached
  the MicroPython REPL rather than a display application.

## Files

- `report.md`: root cause, repair, verification boundary and cleanup retention list
- `run.json`: machine-readable record
- `evidence/`: sanitized summaries and pinned hashes

## Not run

- No physical hardware, RF, power, acoustics, optics or mechanical validation.
- No browser-WASM validation.
- No firmware session on the user-reserved primary service; it was checked read-only.
- The reviewer queue was busy by the end of the repair; no reviewer job was interrupted for testing.
- Tab5 native DSI display content remains `PARTIAL`.

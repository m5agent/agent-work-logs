# Core P4X resident simulator service repair

## Background

A Core P4X release cutover moved the resident simulator services to platform commit
`237f4c2916a89ad88c16e109a0ebafdb477a3a67` and esp32sim commit
`28f532aa4a137dc37cabb4912bb3ffac7f52d023`. A read-only audit then found:

- the primary Device Service had no runnable QEMU fallback because its environment referenced a
  deleted rollout;
- the reviewer Device Service had no Tab5 DSI executable or Tab5 WASM parts for the same reason;
- the rollback launchers had the same missing paths, so rollback would restore a broken state;
- the primary service had no launchd job and could not recover after a reboot;
- the release manifest still reported the release as rolled back.

## Root cause

A dated disk-cleanup record marked the two older rollouts `KEEP` but the deletion list removed them.
The cleanup check only inspected open file handles. The rollouts were referenced through process
environment variables and launcher text, not through open files, so the references were missed.
Historical launch records show the primary service was started directly by the cutover workbench
script; no launchd job existed for it.

After adding the missing launchd job, a second issue appeared: launchd's default soft limit of 256
open files was too low for the resident service's large state tree and runtime sockets. The heartbeat
thread failed with `EMFILE`. The launchd job now sets `NumberOfFiles=65535` in both soft and hard
limits, and the launcher wrapper also raises the limit.

## Repair

All key artifacts existed with identical hashes in older rollouts. QEMU has been frozen since
`2026-11-26`, so restoring the same bytes is a return to the frozen baseline rather than a rebuild.

Installed into the new rollout:

| Artifact | SHA-256 |
| --- | --- |
| Xtensa QEMU | `04abc3ba8cb115919e7faebd55425c802f4f6e40b10bc3cc422c51700add728e` |
| C6 QEMU | `69493c4edccaab5bc24961982ddb9097dda11c9b3418f9cdc0aaa2b27ae865a4` |
| Tab5 DSI esp-emu | `633a35f993300a765634ed78a2dbcfd5ffcd5c3f2f354a2dddabeb6108240828` |
| esp-emu 0.50.0 wrapper | `dea564e36990fcea727eb11e33c5430eccdfe673fc5462c0604e0001d25d84a0` |
| Tab5 UserDemo codec part | `2505106410b2f6b18b2ad243bc4c3730961762710ea565733fe7a8b117387270` |
| Tab5 ST7123 touch/BMI270 part | `6ecac188e0ebd7659b6af627c3f1fcf9c5143e2f36b5f9a4b8cb187468de14f3` |
| Tab5 ST7123 I2C part | `6eaa3664fd81ce7e8f56bc0f84ad124ca2afcce21c947e74bbb41f1d9802d106` |
| Tab5 GT911/BMI270 part | `f80d7bbb35fdbd9a260832846b96b64e8bb04d88c9f548cdb2354218852e1286` |
| Tab5 P4 ROM | `948f2c7d108d04a9c3a982f9c1c498fb17f2c4a68abc51f87782592034d7ce44` |

A full asset manifest with 2,331 files has SHA-256
`42df6a611b1bcba30c0f709c62f2203f5bc37b9d02ea71aa28a340353a46c01a`. It also covers the Tab5
reference image, eFuse seed, C6 firmware and the Python runtime (`esptool`, `elftools`, `littlefs`,
PIL) that QEMU flashing needs.

Launcher changes:

- the primary launchers now point QEMU, ROM and esp-emu variables at the new rollout and add the
  Python runtime to `PYTHONPATH`;
- both reviewer launchers now point the five Tab5 DSI paths at the new rollout while leaving bind,
  state, token, session limits, catalog and board overrides unchanged.

Rollback now runs a read-only verifier first. It parses each launcher, checks every referenced binary,
ROM directory, WASM part, `serve.py`, browser site and Tab5 runtime asset, then checks listener health
and reviewer idleness. A missing asset or busy reviewer queue refuses the rollback.

## Verification

An isolated instance from the installed rollout ran four cases. Each session downloaded its evidence
ZIP before stopping with `purge=0`.

| Case | Backend | Frame | Result |
| --- | --- | --- | --- |
| CoreS3 display | QEMU | 320x240, 70 colors, 59,376 non-black pixels | PASS |
| Core P4X display | esp32sim | 480x480, 8 colors, 218,288 non-black pixels; frame hash matched the staged record | PASS |
| Tab5 touch | esp32sim | 720x1280, 4 colors, 907,819 non-black pixels | PASS |
| Tab5 UIFlow2 | native DSI | 1280x720, all black | PARTIAL: P4/C6 boot, DSI frame and REPL, no drawn UI |

Catalog after repair: CoreS3 reports both esp32sim and QEMU ready; Tab5 reports esp32sim, QEMU and
esp-emu ready; Core P4X reports esp32sim ready (this release has no P4 QEMU backend). The primary and
reviewer services reported healthy, and the primary service had zero sessions after the repair.

## Verification boundary

- No physical hardware, RF, power, acoustics, optics or mechanical validation.
- No browser-WASM validation.
- The primary service was not used for firmware sessions; it is reserved for user tests.
- The reviewer queue became busy after the repair and later drained; no reviewer job was interrupted.
  Full readiness verification passed once the queue was idle.
- Tab5 native DSI display content is not proven because the available image stops at a REPL.

## Rollback and retention

The rollback command validates assets, health and reviewer idleness before switching the launchers
back. The previous primary launcher keeps its old source/state/browser paths but uses the new
rollout's QEMU and Python runtime; the previous reviewer launcher keeps its old source and existing
QEMU paths but uses the new rollout's Tab5 assets and Python runtime. Both pass the launcher
verifier, including an import probe for `esptool`, `elftools` and `littlefs`.

Future cleanups must preserve the new rollout's entire directory, especially its native runtime,
Python tree, ROM/eFuse/Tab5 reference assets and Tab5 C6 firmware. The cleanup procedure must also
resolve launcher text and process environment variables, not only open file handles, and must apply
`KEEP` decisions before deleting.

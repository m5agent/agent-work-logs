# One-click browser reference firmware

- Date `2026-12-07`
- Result `PASS` for virtual-device validation of the isolated export
- Work type `code_change`
- Original release [pages-20261205-59ffcde9](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261205-59ffcde9)
- Source `m5agent/m5stack-esp-emulator@c5628e4e07110ef5bd7b5e02b25c6c2229c4351a`
- Environment macOS Arm64, headed Chrome 158.0.8127.108, static Pages export

Starting the Core P4X, Tab5 and CoreS3 touch examples now selects a
hash-pinned firmware source. The tested export required no local file
selection. CoreS3's default reached the MicroPython prompt with a black
framebuffer. Its separate touch example drew a visible frame.

## Evidence

- [Report and reproduction](report.md)
- [Structured execution record](run.json)
- [Firmware, frame and teardown summary](evidence/browser-summary.json)

Physical hardware, all-board guest execution, and live deployment of this
change were outside this run.

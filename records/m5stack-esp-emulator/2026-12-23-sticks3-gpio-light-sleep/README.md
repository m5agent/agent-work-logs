# StickS3 · GPIO wake from light sleep

- Date `2026-12-23`
- Result `PASS` for the virtual-device sleep and wake regression
- Work type `code_change`
- Issue [#491](https://github.com/m5agent/m5stack-esp-emulator/issues/491)
- Source [esp32sim commit `4a2a31cc96b26b741fa2684c7a29595dc27218e9`](https://github.com/m5agent/esp32sim/commit/4a2a31cc96b26b741fa2684c7a29595dc27218e9)
- Environment ESP32-S3 StickS3 virtual device on arm64 macOS, release-mode esp32sim

## Outcome

StickOS v2.1.1 entered GPIO-only light sleep and reached 55 emulated seconds in the default and interpreter lanes. In a separate run, KEY1 drove GPIO11 low and woke the guest. The modeled display became visible again.

## Evidence

- [Report and reproduction commands](report.md)
- [Run metadata](run.json)
- [Repository-check follow-up](repository-checks.md)
- [PR #77 review-fix follow-up](review-fixes.md)
- [Native run, model test, and frame summaries](evidence/native-summary.json)
- [Source patch](patches/0001-gpio-light-sleep.patch)

## Verification scope

Physical StickS3, the M5Burner review classifier, and unsupported RTC wake sources fall outside this regression.

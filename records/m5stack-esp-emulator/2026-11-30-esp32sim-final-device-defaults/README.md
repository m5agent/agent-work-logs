# ESP32sim final Device Service default candidate

- Date `2026-11-30`
- Result `PARTIAL`
- Work type `code_change`
- Issue [Device Service review Wi-Fi fixture #238](https://github.com/m5agent/m5stack-esp-emulator/issues/238)
- Source `esp32sim 447a0dcb659ac2d591ce11b29d32111ded30d3f2` and `m5stack-esp-emulator 88501ebbb38f240aec482dd28219db2ce1df0be1`
- Environment macOS host, isolated Device Service and Firmware Review, native virtual devices

## Result

The candidate adds native managed STA, StickS3 local provisioning, PaperColor unified profile admission and Tab5 four-channel microphone input. Individual checks passed. The eleven-device default release gate remains partial. The StopWatch Demo Plus acceptance in #238 remains open.

## Evidence

- Build and regression results, device acceptance, and release limits are in the [report](report.md).
- The [run record](run.json) indexes the execution and its disposition.
- The [qualification receipt](evidence/qualification.summary.json) records firmware hashes, profile checks, data-plane observations and reviewer outcomes.
- The [STA board control matrix](evidence/sta-board-controls.summary.json) records 34 isolated guest executions and their finalized packet-capture checks.
- Raw firmware, serial, frames, pcap and service bundles are retained in the execution workspace. The report describes the reproducible public steps.

## Remaining work

The report carries the remaining application, model and reviewer acceptance conditions. The candidate was tested on virtual devices. Electrical behavior, physical radio performance and acoustic performance were outside this test.

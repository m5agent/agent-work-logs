# Dedicated StopWatch managed reviewer

- Date `2026-12-01`
- Result `PASS` for the serial retry of the scoped binding
- Work type `code_change`
- Source issue [#238](https://github.com/m5agent/m5stack-esp-emulator/issues/238)
- Runtime source esp32sim at `d9b9e92bfc924aa2ac10ea540f516a3893fa96c8`
- Environment macOS host and isolated Linux ARM64 virtual worker

Two exact saved StopWatch jobs reached SIM_VERIFIED with same-guest DHCP.
The saved Core2 control kept its original QEMU worker. The preceding series
had a guest reset and remains in the evidence.

- [Report](report.md)
- [Run](run.json)
- [Redacted trial receipts](evidence/trials.json)

The original app's navigation and operation contract remains open.

- [Rebuild at 8ab86940 and serial qualification receipts](evidence/8ab86940-trials.json) (PASS)

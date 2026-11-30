# PaperColor and StackChan native Device Service qualification

- Date `2026-12-01`
- Result `PASS` for the two device defaults and their scoped startup jobs
- Work type `code_change`
- Source [esp32sim 95b970d526e7335188c3ea237819f7c7e1bcb089](https://github.com/m5agent/esp32sim/commit/95b970d526e7335188c3ea237819f7c7e1bcb089)
- Environment isolated native Device Service leases and firmware-review snapshots, with submissions disabled

The PaperColor unified guest reached Wi-Fi, HTTP and BLE checkpoints and accepted button A. Under the panel settling bound the same guest changed its framebuffer. StackChan completed the Bosch AUX, PMIC, INA226 and peripheral checks. Both boards passed paired watcher checks and both startup reviewer trials.

- [Qualification report](report.md)
- [Machine-readable run](run.json)
- [Hash-bound evidence summary](evidence/paired.summary.json)

Hardware validation was `NOT RUN`. Deployment status is tracked separately from this qualification.

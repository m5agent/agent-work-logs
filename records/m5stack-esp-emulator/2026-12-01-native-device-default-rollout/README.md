# Native Device Service cutover

- Date `2026-12-01`
- Work type `deployment`
- Result `PASS` for the primary Device Service and gateway, `PARTIAL` for the reviewer cutover
- Environment staged and resident virtual devices

PaperColor, StackChan and Tab5 switched to esp32sim. All three watcher canaries passed and stopped. The review worker and runtime map were restored after the three resident reviewer canaries failed their observation gates. All shadow reviews had submission disabled.

- [Report](report.md)
- [Run metadata](run.json)
- [Gate receipts](evidence/gate.summary.json)

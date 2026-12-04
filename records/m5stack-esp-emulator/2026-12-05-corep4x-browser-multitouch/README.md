# Core P4X browser multi-contact touch

- Date `2026-12-05`
- Result `PASS` for the scoped browser-WASM cases
- Change `84c97b74c4aa7f108febbffedbfcbf25697ba9d6`
- Execution `virtual-device validation` in an isolated Chrome workbench export

Core P4X indexed touch passed the guest count sequence `1 → 2 → 3 → 2 → 1 → 0`. The other six Core P4X archive fixtures, a CoreS3 tap and Tab5 with its C6 sidecar also passed.

- [Report](report.md)
- [Run metadata](run.json)
- [Browser evidence hashes and assertions](evidence/browser-summary.json)

Physical touch hardware and a new native Device Service execution were not run. The workbench was not deployed.

The PR #417 review follow-up passed the scoped browser and teardown checks. [Follow-up evidence](evidence/review-followup-summary.json)

- [Hidden-page contact release follow-up](followups/hidden-page/report.md)

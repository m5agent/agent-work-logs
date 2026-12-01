# Exploratory-input shadow deployment

- Date 2026-12-01
- Result `PASS` for the exploratory-input repair
- Work type `service_debug`
- Source `firmware-review-service` at `c495e3948a6e208b5fdf75880a6155ce0ee73f74`
- Environment resident shadow reviewer and native esp32sim virtual devices

Seven fresh shadow jobs preserved 31 historical rows. They recorded 24 exploratory request attempts, 23 accepted exploratory inputs, 18 exploratory screen changes, and 26 settled-screen fingerprints across both input paths. Diagnostic observations appeared in the human checklist. Submission events and new agent-submission records were both zero.

- [Run report](report.md)
- [Run metadata](run.json)
- [Evidence summary](evidence/exploration-summary.json)

Physical hardware and browser WASM were NOT RUN. The historical comparison spans two runtime builds.

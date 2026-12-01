# Targeted shadow reviewer validation

- Date 2026-12-01
- Result `PARTIAL`
- Work type `service_debug`
- Source firmware-review-service at `ed1e00cbdf0d5cf7c1b83aa48c765a921e25e6e7`
- Environment resident shadow reviewer and native esp32sim virtual devices

All seven fresh reviews reached terminal states and preserved the full historical rows. Guest health passed 4/4 previously affected jobs and 4/4 previously missing inventories became usable. The approval-reuse reason was only `no_anchor` for 7/7 jobs. The batch recorded 0/0 confirmed-input fingerprints and 0 `SIM_VERIFIED` verdicts. Submission events and ledger changes were both zero.

- [Run report](report.md)
- [Run metadata](run.json)
- [Evidence summary](evidence/targeted-shadow-summary.json)

Physical hardware and browser WASM were NOT RUN. Both Python suites ran 572 tests and passed.

# Guest-progress rollout redo

- Date `2026-12-01`
- Result `PASS` for the cutovers and the independent replay workflow. Final guest-health validation stayed partial across the batch.
- Work type `service_debug`
- Reference [earlier rollout and rollback](../2026-12-01-guest-progress-shadow-rollout/report.md)
- Source `48488b95cd7c5cfee1677f2f09a6acb096f98e47` and `fa03d91b7b86dc197f64542cadfa4b74eb7c38c5`
- Environment native esp32sim virtual devices and the local firmware reviewer in shadow mode

## Result

Both services passed live readback. Twelve fresh jobs preserved all historical source rows and yielded zero submission events. The same-session logs explain the final health downgrade on each affected firmware.

## Evidence

- [Full report](report.md)
- [Execution summary](run.json)
- [Bounded per-job measurements](evidence/shadow-redo-summary.json)

Hardware and browser WASM were outside the native service execution scope.

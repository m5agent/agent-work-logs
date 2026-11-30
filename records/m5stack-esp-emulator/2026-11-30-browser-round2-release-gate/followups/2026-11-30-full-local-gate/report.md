# Full local Pages release gate

Browser-WASM virtual-device validation on PR #296 head `7f37913a5993db7fbd44a6bc73676033b1f53351`. The source-built esp32sim fork pin was `4cbb3e94091442386cea09aa2f1287725c1b995e`. The local mixed export manifest was `9fc8e44e278593be4482bdf964a2d0c65c49bbff153f8bddbe90d57f3463d687`. [PR #296](https://github.com/m5agent/m5stack-esp-emulator/pull/296)

| Lane | PASS | FAIL | NOT RUN |
| --- | ---: | ---: | ---: |
| Required browser defaults | 44 | 0 | 0 |
| Frozen QEMU-WASM diagnostics | 43 | 1 | 0 |

The one-worker run completed all 88 checks. All 19 rows that had been skipped after the earlier CoreS3 failure ran and passed. Both local CoreS3 QEMU-WASM fixed examples passed this time. The StickC Plus QEMU-WASM fixed example stalled before its guest-ready marker after an I2C driver message. The case timed out and all observed Workers closed. Its required esp32sim probe passed with guest input and screen evidence.

The required PaperDIY editor completed 64 assertions. After hardware reset the same VM reached the new ready marker on console epoch 1 and executed the follow-up Python program. The normal Stop path closed all Workers before the browser closed. The earlier hosted failure remains recorded in the [preflight follow-up](../2026-11-30-source-bound-preflight/report.md).

The [gate summary](gate-summary.json) binds every case to its runner and report hashes. A separate [hosted preview](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46342172399) was still executing the serial gate when this result was archived. Pages deployment and live checks are pending.

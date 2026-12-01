# Guest-progress reviewer rollout and rollback

- Date 2026-12-01
- Result PARTIAL
- Work type service_debug
- Source coordinator-requested guest-progress rollout and serial shadow replay
- Source versions and exact digests [run.json](run.json)
- Environment macOS launchd and local esp32sim Device Service

The Device Service candidate passed virtual-device qualification and live readback. The reviewer merge passed both Python suites and deployed in shadow mode with submission disabled. The first replay selected the in-place retry route. Both services were restored after that job finished, and the 12-job measurement was stopped.

- [Deployment, qualification and rollback report](report.md)
- [Sanitized single-job evidence summary](evidence/replay-summary.json)
- Patches and reproduction project are inapplicable. The candidate and its measured build identity are recorded in the run manifest.
- Physical hardware, browser WASM and independent replay of the remaining jobs were outside the executed scope.

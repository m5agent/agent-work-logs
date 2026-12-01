# Native Device Service rollout on the final fixtures milestone

Release `e9a7ad494d1f1c30ee3860bc6978c1ad7a675b3e-native-final-fixtures-20261202` runs native fork `c51955bc06e123b98a371208e12598a0152354ac` from host merge `e9a7ad494d1f1c30ee3860bc6978c1ad7a675b3e`. The package passed another CoreS3 15/15 and ADV 11/11 with the service overlay applied. The three original-image replays passed on the staged release. [Host PR](https://github.com/m5agent/m5stack-esp-emulator/pull/360)

The primary and gateway switched at 2026-12-01T18:50:23.485611+00:00. Health, the 37-device catalog, browser assets and retained session history read back. A watcher request with the runtime omitted selected esp32sim, passed exact session checks and stopped cleanly.

The review Device Service switched at 2026-12-01T18:50:30.890056+00:00 after its jobs and leases drained. The saved StopWatch startup canary stayed on esp32sim. Boot and UI, virtual observation and device state passed. The overall reviewer outcome was `SIM_PARTIAL` with `E_CLAIM_COVERAGE_PARTIAL`. The shadow control process and config were preserved, with submission disabled and zero submission events. Final reviewer readback completed at 2026-12-01T18:51:43.057546+00:00.

Each role retained its two previous releases and the rollback restores the saved role launchers and baseline health. This is a native virtual-device rollout. [Qualification record](report.md) · [Readback receipts](evidence/rollout.summary.json)

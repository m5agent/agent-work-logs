# Resident esp32sim backend rollout

- Date `2026-12-01` (Asia/Shanghai)
- Result PASS for the three service cutovers and successor smokes.
- Work type resident service rollout.
- Source `m5stack-esp-emulator @ b67327f3bcd48d0d833eea38dc97840006a09a56`.
- Environment ARM64 macOS Device Services and firmware reviewer, with the separate managed StopWatch worker.

- [Operations and rollback](report.md)
- [Run identity and checks](run.json)
- [Live readback](evidence/live-verification.json)
- [Rollout retention](evidence/retention.json)

The managed StopWatch application remains partial. One older rollout still serves an unrelated listener and active QEMU processes.

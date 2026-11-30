# Device Service esp32sim issue fixes

- Date `2026-11-30`
- Result `PARTIAL` with completed release and documented reviewer limits
- Work type `code_change`
- Source `m5agent/m5stack-esp-emulator @ c002797171bb35accf785787efffe4390c679859`
- Environment macOS arm64 native Device Service with virtual-device validation

## Conclusion

PR #308 and the resident rollout completed. All requested issue states were observed
in native Device Service sessions. The rebuilt-fixture reviewer verdicts match the
prior rollout. The pinned external pronunciation playback remains unverified.

## Files

- [Report](report.md)
- [Structured run](run.json)
- [Issue replays](evidence/issue-replays.summary.json)
- [Reviewer parity](evidence/reviewer-parity.summary.json)
- [SD seed reconstruction](evidence/seed-reconstruction.summary.json)
- [Runtime defaults](evidence/default-runtime.summary.json)

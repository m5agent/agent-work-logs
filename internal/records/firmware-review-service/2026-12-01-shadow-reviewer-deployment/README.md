# Hardened firmware reviewer shadow deployment

- Date — 2026-12-01
- Result — PARTIAL
- Work type — code integration and service deployment
- Source — delegated shadow rollout
- Revision — \`firmware-review-service @ d1b296d50b491a9296310d21cd649438bef949d4\`
- Environment — resident macOS reviewer, Python 3.9.6, Tab5 virtual-device validation

The source branches were merged, the six deployed helper fixes were carried forward,
and the resident launchd service passed health and readiness. The dry run finished
as \`manual_review / SIM_PARTIAL\` after 324.638 seconds of wall time.
The attempt has 0 submission events.

[Deployment report](report.md) · [Run record](run.json) · [Evidence summary](evidence/deployment.summary.json)

The boot-base binaries passed checksum verification. The one-job smoke scope
covers the Tab5 pending review path. Physical hardware, the Linux review worker,
and individual app-only boot paths were outside this deployment smoke.

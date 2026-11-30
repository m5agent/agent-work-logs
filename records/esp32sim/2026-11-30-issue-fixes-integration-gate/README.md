# esp32sim issue fixes integration

- Date `2026-11-30`
- Result `FAIL` for the integration gate
- Work type `code_change`
- Candidate `2497e59ad2550044c198ede336542d8fb8c2b08e`
- Environment macOS Apple Silicon, native and WASM virtual-device validation

The four branches were merged locally. The requested tag was withheld after the Tab5 runner failed under macOS Bash 3.2. See the [gate report](report.md) and [execution receipt](run.json) for per-lane results. The [guest capture summary](evidence/guest-captures.summary.json) binds artifacts to the candidate.

Physical hardware and public Pages were outside this integration gate.

[Follow-up on the Bash 3.2 fixes and green gate](followups/2026-11-30-bash32-launcher-retest/README.md)

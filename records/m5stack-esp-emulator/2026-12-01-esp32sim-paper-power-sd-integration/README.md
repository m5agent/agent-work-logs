# Paper power-key and SPI SD integration

PaperMono and PaperColor passed their original UIFlow2 power-key observations in
native Device Service and Chrome. PaperColor passed seeded SPI SD read, write,
readback, and restore. Empty-card checks rejected the initial read on both paths.

- [Technical report](report.md)
- [Run record](run.json)
- [Evidence summary](evidence/paper-and-issues.summary.json)

The scope is virtual-device validation. Hardware measurements and resident
cutover are outside this record.

- [Backend milestone and PaperColor fixture recheck](followups/2026-12-01-native-backend-milestone/README.md)

- [Six ordinary defaults and the scoped Atom reviewer routes](followups/2026-12-01-native-defaults-release/README.md)

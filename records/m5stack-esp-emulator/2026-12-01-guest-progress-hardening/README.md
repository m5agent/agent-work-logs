# Guest CPU progress hardening

- Date 2026-12-01
- Result PASS for the retirement and telemetry concurrency regressions
- Type code change
- Sources esp32sim at `107402fc6adcda11a6e6ebadb2e3d3453ef02fe0` and m5stack-esp-emulator at `c0520d76b9f62d19d8ec35b2027d79ea391d7f94`
- Environment macOS ARM64, Python 3.12, virtual ESP32-S3 and Cardputer-ADV

The fork excludes synthetic stub returns and trapping instructions from guest retirement. The host lets input and stop complete while a telemetry reply is held, then omits the late reply from stopped session state.

See the [report](report.md), [structured record](run.json), and [Cardputer-ADV summary](evidence/cardputer-adv-summary.json).

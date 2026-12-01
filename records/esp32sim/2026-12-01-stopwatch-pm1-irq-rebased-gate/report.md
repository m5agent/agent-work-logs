# Rebased StopWatch PM1 IRQ gate

The fork integrated `b3593809c5079014eef8cbc3abd4bce94eb9901f` over `077b318dbc2828c720c8963766430de3668f7a02` and tagged it [m5-milestone-stopwatch-pm1-irq-20261201](https://github.com/m5agent/esp32sim/tree/m5-milestone-stopwatch-pm1-irq-20261201). The fix detects the first falling guest GPIO edge against the PM1 pin's configured pull-up.

| Gate | Result |
| --- | --- |
| Release workspace tests | 2,078 passed |
| Native and WASM Clippy | PASS |
| WASM build | PASS |
| S3, C3, C6, P4 hello and Pocket Tank sentinels | Matched exit status, console hash and instruction counts |
| CoreS3 docs and SD | 15/15 |
| Cardputer ADV docs and SD | 11/11 |
| Tab5 | 25 PASS, one DOCS-DEFECT, two NOT RUN |

Tab5 used the original C6 app `09e9c2db28e5bd0d32a6f0985df994c4a8b4215d1450043f97a92d2685f383bb`. The ESP image contains the unique known 252-byte function at `0x4208084c`. The in-fork harness used `stub=0x4208084c=0` in place of ELF symbol lookup. The original speaker sketch retains its malformed include. The pinned docs provide neither the exact RS485 sketch nor a Tab5-specific UIFlow2 sketch, so those two entries remain NOT RUN.

The earlier scoped PM1 test read IRQ `0x02` in both patched guest runs. The service baseline returned `0x00`. [Same-guest PM1 evidence](https://github.com/m5agent/agent-work-logs/blob/e01e6c9e2595a45ce024ffd0ed31f2bc16cf3eeb/records/m5stack-esp-emulator/2026-12-01-stopwatch-pm1-and-managed-review/report.md)

These results cover virtual-device behavior and build checks. The managed StopWatch station review and physical hardware have separate acceptance.

# CoreMatrix native Device Service readback

- Date · 2026-12-01
- Result · PASS for Device Service and existing review replays. PARTIAL for CoreMatrix reviewer admission.
- Work type · Service validation
- Source · [CoreMatrix PR #335](https://github.com/m5agent/m5stack-esp-emulator/pull/335), 196e944c1cee43e74e8b607eb3add3dd9491b003
- Environment · arm64 macOS, native esp32sim, official UIFlow2 v2.5.4

The stock session selected esp32sim with the runtime omitted and exercised
the CoreMatrix display, USB REPL and A/B/C inputs. The shadow CoreMatrix
firmware review stopped during device admission.

- [Report](report.md)
- [Execution identity](run.json)
- [Verification summary](evidence/verification.summary.json)

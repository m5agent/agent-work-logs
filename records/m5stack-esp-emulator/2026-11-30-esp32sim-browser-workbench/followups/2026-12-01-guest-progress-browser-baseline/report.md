# Guest progress regression checks

Fork `bad0596ccbf9581124b4a381e17709cc675e5481` passed 2,100 workspace tests with the same release-mode flags that gave 2,097 passes on `8c428b8b8971a8f46309b7f405d61a66ec040cc3`. Both runs had zero failures and 35 filtered cases. Both Clippy lanes, the four native sentinels, the 15 CoreS3 docs cases and the 11 Cardputer-ADV docs cases passed on the exact baseline. The separate Tab5 suite returned 25 PASS, one known Speaker source defect, and two cases with no original Tab5-specific example.

The local browser export used manifest `95ef4466de600be76046aadb32835c881e8215730868295fb9928bce5fea0ef2` and WASM `8d2f98827d5b8120edd7b34e35c81cab6a5370e472eb4c113bec553b96370df7`. Original Cardputer-ADV CAP and CoreS3 CC1101, LoRa1262 and LoRa868 pairs exchanged their expected payloads. Each pair proved isolation before pairing and after disconnection, and ended with zero Workers. The RF433T, Finger and PDM originals and detached checks also passed on that export.

No regression against 8c428b8b was observed in these virtual-device checks. The source commit precedes the P4 Xesppie change and the separate UART and radio attachment batch. Hosted Pages and physical hardware were NOT RUN.

[Bounded receipt with commands, report hashes and exact firmware identities](evidence.summary.json) · [8c428b8b comparator](https://github.com/m5agent/agent-work-logs/blob/8d43bbe4619d657d7b322ca80f60ad7a88b4438b/records/m5stack-esp-emulator/2026-11-30-esp32sim-browser-workbench/followups/2026-12-01-cores3-rf-finger-pdm/report.md)

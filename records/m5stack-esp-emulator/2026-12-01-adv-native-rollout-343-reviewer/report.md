# ADV native rollout and resident reviewer replay

Device Service `5980404495e86d6a4b1d2786cc31542f701e8ff2` deployed with esp32sim `30539bf1a48bb1406716517ec763de9928da6fc1`. The gateway bundle was rebuilt from the same service tree with browser runtime `d9b9e92bfc924aa2ac10ea540f516a3893fa96c8`. The ADV backlight fix is pinned through [PR #347](https://github.com/m5agent/m5stack-esp-emulator/pull/347).

| Role | Cutover | Readback |
| --- | --- | --- |
| Primary Device Service and gateway | 2026-12-01 17:15:43 CST | Matching 37-device catalogs, gateway assets verified, and stopped-session history readable |
| Review Device Service | 2026-12-01 17:17:23 CST | 37 catalog entries, health ready, and stopped-session history readable |
| Reviewer control | Existing process | Health ready, reviewer app and review-sta selection module matched `65b2c60feb70d2a90eb88820da67d4530f009f20` byte for byte |

## Virtual-device canaries

- Cardputer-ADV mesh-rs 0.5.5, SHA-256 `efb033a59e99d5015ca5ee11fad640e9950b7f770433c5c022114d96d600177e`, selected esp32sim with the runtime omitted. Enter advanced the guest framebuffer, and 63.2 seconds of consecutive samples stayed nonblack. The isolated preflight measured 63.2 seconds.
- The GitHub watcher catalog lookup succeeded. A StackChan firmware session with runtime omitted passed 14 checks including serial, frame, evidence and stopped history. Image SHA-256 `5e4b5ea08b398396f7d1accec14df2e4f5c711ee3f73476e247a51b870603215`.
- The standard StackChan review canary returned `SIM_VERIFIED` with submission disabled. The resident reviewer API cloned the exact [#343](https://github.com/m5agent/m5stack-esp-emulator/issues/343) Geoputer snapshot. Its session and execution plan selected esp32sim review-sta. The serial and crash receipts lacked the historical interrupt-watchdog and dump re-entry signatures. The job reached `SIM_PARTIAL` with error code `E_INTERACTION_CLAIM_PARTIAL` and submission disabled.

The reviewer control process predated this cutover and its code and configuration matched the baseline. Its app has the generic selector at the verified commit. The prior CoreMatrix profile and dedicated StopWatch dispatcher are absent from that app, while their map entries and the dedicated worker endpoint are present.

The primary and review services each have role-specific rollback scripts. The combined rollback reverses the review Device Service first. The prior two rollback releases were retained per service role, along with older releases referenced by active launchers or processes.

[Readback and exact firmware identities](evidence/rollout-summary.json)

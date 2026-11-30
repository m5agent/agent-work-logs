# StopWatch browser default qualification

Chrome virtual-device validation on the Next Pages candidate selected the esp32sim default without an engine override. The source-built runtime uses fork revision `95c38ee42a52d3523b1e11aae1b9506383a16d39`, WASM SHA-256 `6231182b233dc5a560af56b5fe0364b5980ab0a1bb532d4e8a8cd2670ca16e3c` and manifest SHA-256 `e993790c8c639da6679c5ea3aba72d057dc0d824a0f37cdb9f97a6b7f328071c`.

| Guest | Browser evidence |
| --- | --- |
| Stock UIFlow2 v2.5.3 | Home showed OFFLINE and DEVELOP, Button A opened Settings, and the brightness touch changed 50% to 100%. |
| Stock UIFlow2 v2.5.5 | Home showed OFFLINE and DEVELOP, Button A opened Settings, and the brightness touch changed 100% to 25%. |
| Composed UIFlow2 editor | File upload, UTF-8 and multiline programs, syntax and runtime errors, pause/resume, KeyboardInterrupt and another Run passed. The guest drew RGB565 red on all 170,499 pixels within the visible 466 × 466 round aperture. |
| Fixed touch fixture | The guest observed the touch and release, and the frame changed. |

All four test cases used real Workers and observed zero guest Workers after Stop. The [bounded receipt](evidence.summary.json) includes the exact firmware, frame and test-report hashes. Test sources bind their verdicts to those inputs.

The first editor attempt blocked the official base image request in the harness. The next run booted and printed the firmware driver's logical 468 × 468 size. The final harness validated the separate 466 × 466 observed framebuffer and the guest's brightness readback. The stock readiness source uses the previously verified rendered-screen predicate. [Original stock investigation](https://github.com/m5agent/agent-work-logs/blob/4e90bfcfd9e35781295aea034871e9b20cdb7b8e/records/m5stack-esp-emulator/2026-11-30-browser-round2-release-gate/followups/2026-11-30-stopwatch-stock-readiness/report.md)

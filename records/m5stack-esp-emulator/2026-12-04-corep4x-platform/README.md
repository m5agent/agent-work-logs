# Core P4X simulator integration

- Date `2026-12-04`
- Result PASS for the specified virtual-device cases
- Work type `code_change`
- Source [m5stack-esp-emulator](https://github.com/m5agent/m5stack-esp-emulator)
- Environment isolated native Device Service and local static workbench on macOS arm64

## Result

Device Service exercised all six Arduino examples and the factory UserDemo on the ESP32-P4 rev3 model. The factory swipe reached the Function screen. Tab5 and CoreS3 boot and display regression checks also passed. Chrome ran the display, touch and factory UserDemo on the isolated export. The throttled factory drag reached Function and Stop removed the Worker.

## Evidence

- [Report](report.md)
- [Run receipt](run.json)
- [Native firmware, runtime, ROM, frames and evidence ZIP hashes](evidence/device-service.json)
- [Browser build, firmware, input timing, frames and cleanup](evidence/browser.json)
- [Prior direct esp32sim archive results](evidence/backend-archive.json)

## Limits

Physical hardware, audio PCM, Ethernet, optional C6, USB host, CSI/JPEG, SD and the power-button state machine remain outside this run.

## Review follow-up

Nine Chrome virtual-device cases passed, including the Core P4X one-contact browser boundary and Tab5 and CoreS3 regressions. [Follow-up evidence](evidence/browser-review-summary.json)

The touch lane clarification and overlapping primary pointer regression passed the host contracts. [Contract evidence](evidence/touch-lanes-contract-summary.json)

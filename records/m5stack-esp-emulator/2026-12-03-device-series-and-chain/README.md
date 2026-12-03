# ESP Emulator device series and Chain Captain

- Date: 2026-12-03
- Result: PARTIAL
- Work type: code_change
- Source: [PR 379](https://github.com/m5agent/m5stack-esp-emulator/pull/379)
- Revision: `469e432297cee8a236fa71eb9dacaa25cf8275c6`
- Environment: Chromium, native Device Service and esp32sim virtual device

The device pickers group by product series. Chromium exercised the picker at desktop and phone widths. The Chain UART backend reproduced the official firmware's encoder display transition.

- [Report](report.md)
- [Run metadata](run.json)
- [Virtual-device evidence](evidence/chain.json)

Firmware validation covers Chain Captain and the Encoder. The other four accessory inputs, full Unit matrix and browser WASM guest validation were not run. Local service cutover is outside this record.

# ESP Emulator device series and Chain Captain

- Date: 2026-12-03
- Result: PARTIAL
- Work type: code_change
- Source: [PR 379](https://github.com/m5agent/m5stack-esp-emulator/pull/379)
- Revision: `2c3e6295b25944b9de5932a2ac95b7c82ebdbcd6`
- Environment: Chromium, native Device Service and esp32sim virtual device

The device pickers group by product series. Chromium exercised the picker at desktop and phone widths. The Chain UART backend reproduced the official firmware's encoder display transition.

- [Report](report.md)
- [Run metadata](run.json)
- [Virtual-device evidence](evidence/chain.json)

Firmware validation covers Chain Captain and the Encoder. Browser WASM validation covers the predefined CoreS3 Dual Kmeter example. The other four accessory inputs and full Unit matrix were not run. The merged build was deployed and read back through its browser and native-service paths.

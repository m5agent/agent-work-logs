# Browser workbench Pages release

The standard hosted workflow deployed main `9d90b90e3cdc3ba00b9e020e5607a2dd4c7a89c3`. [Production run](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46476741325) [Release tag](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261201-9d90b90e)

Manifest SHA-256 `e42b4f52cb348ee3f9fb4691020ee3f497b817c9347e39bd76c121cbabcdf89b`. Release archive SHA-256 `575544c12808fd28b90c189ce77ff13caea54745129c6c66108a0f2cb45a4070`. All 2222 HTTPS asset sizes and SHA-256 hashes matched the hosted export. The runtime was built from fork `b4f231005cf48d8d3d539929f711ff04c3bb4c8b`, WASM SHA-256 `300bff3079358e01015cbec5233c710b178eeb9c4367b0843bc25ffd689d9227`.

## Hosted release gate

| Lane | PASS | FAIL | NOT RUN |
| --- | ---: | ---: | ---: |
| Required | 51 | 0 | 0 |
| Frozen QEMU-WASM diagnostics | 57 | 6 | 0 |

- `cardputer-adv/cardputer-keyboard` FAIL. Error: Original IRQ observation timed out: keyboard I public callback plus press/release
- `stackchan/uiflow-editor` FAIL. Error: QMP qom-get timed out
- `core2/uiflow-editor` FAIL. Error: Guest observation timed out: new UIFlow boot after hardware reset
- `atom-matrix-v11/uiflow-buttons` FAIL. Error: Guest button observation timed out: button pressed
- `papers3/uiflow-editor` FAIL. AssertionError [ERR_ASSERTION]: utf8-print-source-reached-same-guest
- `stickc-plus/fixed` FAIL. Guest ready timed out

## Chrome virtual-device validation

All selector observations and the listed guest checks are bound to this live manifest. The earlier release records the wider guest coverage. [Runtime and guest receipts](summary.json) [Earlier live matrix](https://github.com/m5agent/agent-work-logs/blob/c6dfa91e97de909a9988d730e84f15370e8fc10a/records/m5stack-esp-emulator/2026-11-30-browser-round2-release-gate/followups/2026-11-30-stopwatch-pages/report.md)

| Device | Browser admission | Default | Live evidence |
| --- | --- | --- | --- |
| nesso-n1 | esp32sim | esp32sim | PASS selector. PASS admitted esp32sim fixed guest probe |
| nanoc6 | esp32sim | esp32sim | PASS selector. Guest NOT RUN on this export |
| atom-echo | Excluded | — | PASS selector. Guest NOT RUN on this export |
| atom-lite | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| atom-matrix | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS admitted esp32sim fixed guest probe |
| atom-matrix-v11 | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS admitted esp32sim fixed guest probe |
| atomu | Excluded | — | PASS selector. Guest NOT RUN on this export |
| basic-v27 | esp32sim | esp32sim | PASS selector. PASS admitted esp32sim fixed guest probe |
| core2 | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS admitted esp32sim fixed guest probe |
| m5stick | esp32sim | esp32sim | PASS selector. PASS admitted esp32sim fixed guest probe |
| stickt2 | esp32sim | esp32sim | PASS selector. PASS admitted esp32sim fixed guest probe |
| stickc | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| stickc-plus | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| stickc-plus-se | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| stickc-plus2 | esp32sim, qemu-wasm | qemu-wasm | PASS selector. PASS admitted esp32sim fixed guest probe |
| tab5 | esp32sim | esp32sim | PASS selector. PASS stock v2.5.3 GT911 touch / PASS stock v2.5.4 GT911 touch / NOT RUN stock rev 3 launcher and touch. Both exact stock images select rev 0 |
| atom-echos3r | esp32sim | esp32sim | PASS selector. PASS admitted esp32sim fixed guest probe |
| atoms3 | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| atoms3-lite | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| atoms3r | esp32sim, qemu-wasm | qemu-wasm | PASS selector. PASS admitted esp32sim fixed guest probe |
| atoms3r-cam | esp32sim | esp32sim | PASS selector. PASS admitted esp32sim fixed guest probe |
| atoms3r-m12 | esp32sim | esp32sim | PASS selector. PASS admitted esp32sim fixed guest probe |
| atoms3u | esp32sim | esp32sim | PASS selector. PASS admitted esp32sim fixed guest probe |
| cardputer | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| cardputer-adv | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS CC1101 peer and RX sequence / PASS LoRa1262 peer and RX text / PASS LoRa868 peer and RX text |
| cores3 | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS Ultrasonic-I2C 1000 → 321 → 1777 mm / PASS Relay open → closed → open |
| dial | esp32sim | esp32sim | PASS selector. Guest NOT RUN on this export |
| papercolor | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS original fixed display/input probe / PASS composed editor and native EPD refresh / PASS guest A/B or GT911 press and release / PASS I2C RTC write, readback and clock advance / PASS original mic recording and replay (700 Hz) / PASS original mic recording and replay (1200 Hz) / PASS original mic silence control / FAIL initial stock microSD replay without a seed / PASS original m5pm1-1 PM1 timer reboot / PASS original wakeup-2 PM1 timer reboot / PASS original microSD with a test-only seed on live WASM |
| paperdiy | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS original fixed display/input probe / PASS composed editor and native EPD refresh / PASS guest A/B or GT911 press and release |
| papermono | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS original fixed display/input probe / PASS composed editor and native EPD refresh / PASS guest A/B or GT911 press and release / PASS I2C RTC write, readback and clock advance |
| papers3 | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS original fixed display/input probe / PASS composed editor and native EPD refresh / PASS guest A/B or GT911 press and release / PASS I2C RTC write, readback and clock advance |
| stackchan | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS fixed display and touch / PASS eight servo poses and matching UART readbacks / PASS editor Run, Interrupt and rerun / PASS PMIC power key in original guest driver / PASS all three Si12T zones in original guest driver |
| stamplc | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS admitted esp32sim fixed guest probe |
| sticks3 | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| stopwatch | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| corematrix | qemu-wasm | qemu-wasm | PASS selector. Guest NOT RUN on this export |

The corrected rev 3 station diagnostic verifies the C6 transport separately. Physical hardware validation is NOT RUN. [Rev 3 evidence](https://github.com/m5agent/agent-work-logs/blob/c6dfa91e97de909a9988d730e84f15370e8fc10a/records/m5stack-esp-emulator/2026-11-30-browser-round2-release-gate/followups/2026-11-30-tab5-fork-regression/report.md)


The #255 team archived 34 passing Chrome checks against the same public manifest. [Hosted fixture replay](https://github.com/m5agent/agent-work-logs/blob/208e88ffc4d11a80ea2419976ba81fe99a793fcf/records/m5stack-esp-emulator/2026-11-30-esp32sim-browser-workbench/followups/2026-12-01-hosted-workbench-fixtures-46476741325/report.md)

# Browser workbench Pages release

The standard hosted workflow deployed main `d7ef480b1b7de9914f50fc085b446566f025fba4`. [Production run](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46433592737) [Release tag](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261201-d7ef480b)

Manifest SHA-256 `4a717d271e2b359126a245258f32c684584073f965f5ebb23ab30f3f9c8dbba2`. Release archive SHA-256 `b46d9291d44d0307a6d3ff7bd5f13893f6175964afa56e19f3f5fb402070ac51`. All 2215 HTTPS asset sizes and SHA-256 hashes matched the hosted export. The runtime was built from fork `7993285e7b82884b1d3f1bc75da2ff2962bc743f`, WASM SHA-256 `c7281502fcdd6bc34e14f05d2459da1f9d9b4c215b3a48a125dc0448377a22eb`.

## Hosted release gate

| Lane | PASS | FAIL | NOT RUN |
| --- | ---: | ---: | ---: |
| Required | 48 | 0 | 0 |
| Frozen QEMU-WASM diagnostics | 50 | 1 | 0 |

- `atoms3-lite/fixed` FAIL. Guest panic or Python traceback

## Chrome virtual-device validation

All selector observations and the listed guest checks are bound to this live manifest. The earlier release records the wider guest coverage. [Runtime and guest receipts](summary.json) [Earlier live matrix](https://github.com/m5agent/agent-work-logs/blob/c6dfa91e97de909a9988d730e84f15370e8fc10a/records/m5stack-esp-emulator/2026-11-30-browser-round2-release-gate/followups/2026-11-30-stopwatch-pages/report.md)

| Device | Browser admission | Default | Live evidence |
| --- | --- | --- | --- |
| nesso-n1 | esp32sim | esp32sim | PASS selector. Guest NOT RUN on this export |
| nanoc6 | esp32sim | esp32sim | PASS selector. Guest NOT RUN on this export |
| atom-echo | Excluded | — | PASS selector. Guest NOT RUN on this export |
| atom-lite | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| atom-matrix | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| atom-matrix-v11 | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| atomu | Excluded | — | PASS selector. Guest NOT RUN on this export |
| basic-v27 | esp32sim | esp32sim | PASS selector. Guest NOT RUN on this export |
| core2 | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| m5stick | esp32sim | esp32sim | PASS selector. Guest NOT RUN on this export |
| stickt2 | esp32sim | esp32sim | PASS selector. Guest NOT RUN on this export |
| stickc | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| stickc-plus | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| stickc-plus-se | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| stickc-plus2 | esp32sim, qemu-wasm | qemu-wasm | PASS selector. Guest NOT RUN on this export |
| tab5 | esp32sim | esp32sim | PASS selector. PASS stock v2.5.3 GT911 ADC touch / PASS stock v2.5.4 GT911 ADC touch / NOT RUN stock rev 3 launcher and touch. Both exact stock images select rev 0 |
| atom-echos3r | esp32sim | esp32sim | PASS selector. Guest NOT RUN on this export |
| atoms3 | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| atoms3-lite | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| atoms3r | esp32sim, qemu-wasm | qemu-wasm | PASS selector. Guest NOT RUN on this export |
| atoms3r-cam | esp32sim | esp32sim | PASS selector. Guest NOT RUN on this export |
| atoms3r-m12 | esp32sim | esp32sim | PASS selector. Guest NOT RUN on this export |
| atoms3u | esp32sim | esp32sim | PASS selector. Guest NOT RUN on this export |
| cardputer | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| cardputer-adv | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS CC1101 peer and RX sequence / PASS LoRa1262 peer and RX text / PASS LoRa868 peer and RX text |
| cores3 | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS Ultrasonic-I2C 1000 → 321 → 1777 mm / PASS Relay open → closed → open |
| dial | esp32sim | esp32sim | PASS selector. Guest NOT RUN on this export |
| papercolor | esp32sim, qemu-wasm | qemu-wasm | PASS selector. Guest NOT RUN on this export |
| paperdiy | esp32sim, qemu-wasm | qemu-wasm | PASS selector. Guest NOT RUN on this export |
| papermono | esp32sim, qemu-wasm | qemu-wasm | PASS selector. Guest NOT RUN on this export |
| papers3 | esp32sim, qemu-wasm | qemu-wasm | PASS selector. Guest NOT RUN on this export |
| stackchan | esp32sim, qemu-wasm | esp32sim | PASS selector. PASS fixed display and touch / PASS eight servo poses and matching UART readbacks / PASS editor Run, Interrupt and rerun / PASS PMIC power key in original guest driver / PASS all three Si12T zones in original guest driver |
| stamplc | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| sticks3 | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| stopwatch | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| corematrix | qemu-wasm | qemu-wasm | PASS selector. Guest NOT RUN on this export |

The corrected rev 3 station diagnostic verifies the C6 transport separately. Physical hardware validation is NOT RUN. [Rev 3 evidence](https://github.com/m5agent/agent-work-logs/blob/c6dfa91e97de909a9988d730e84f15370e8fc10a/records/m5stack-esp-emulator/2026-11-30-browser-round2-release-gate/followups/2026-11-30-tab5-fork-regression/report.md)

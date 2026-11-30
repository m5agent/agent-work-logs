# Browser workbench Pages release

The standard hosted workflow deployed main `0655cb3e84e9e7d45a768c2c7aea13494efceec8`. [Production run](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46405238255) [Release tag](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261130-0655cb3e)

Manifest SHA-256 `b2fe8319ef84404eeb0b5a8ce68fdbaf1b942fd8cf97b966b82b8f2a728cd93b`. Release archive SHA-256 `0e27645c75fcdf7404a5a2cd12cced9a6a06e8314ca9ddb8a9d16fb9e5612065`. All 2215 HTTPS asset sizes and SHA-256 hashes matched the hosted export. The runtime was built from fork `d426316db1d8fee9ddbc859d2b39c3877e567235`, WASM SHA-256 `282058131afb75cb9b99518fedd489ab6a616f0e8c6fe5e9c96b9989725327bf`.

## Hosted release gate

| Lane | PASS | FAIL | NOT RUN |
| --- | ---: | ---: | ---: |
| Required | 45 | 0 | 0 |
| Frozen QEMU-WASM diagnostics | 46 | 1 | 0 |

- `stamplc/uiflow-editor` FAIL. Error: Guest panic while new UIFlow boot after hardware reset (LoadStorePIFAddrError)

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
| stackchan | esp32sim, qemu-wasm | qemu-wasm | PASS selector. Guest NOT RUN on this export |
| stamplc | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| sticks3 | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| stopwatch | esp32sim, qemu-wasm | esp32sim | PASS selector. Guest NOT RUN on this export |
| corematrix | qemu-wasm | qemu-wasm | PASS selector. Guest NOT RUN on this export |

The corrected rev 3 station diagnostic verifies the C6 transport separately. Physical hardware validation is NOT RUN. [Rev 3 evidence](https://github.com/m5agent/agent-work-logs/blob/c6dfa91e97de909a9988d730e84f15370e8fc10a/records/m5stack-esp-emulator/2026-11-30-browser-round2-release-gate/followups/2026-11-30-tab5-fork-regression/report.md)

Tab5 stock v2.5.4 timed out during browser loading on its first live attempt, before Worker creation. An independent replay completed the guest and touch checks. Both receipts are retained.
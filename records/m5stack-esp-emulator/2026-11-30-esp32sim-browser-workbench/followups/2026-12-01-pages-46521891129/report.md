# Browser workbench Pages release

The standard production workflow deployed main `ec8ea93293d61605a6e555067f55321828d22a06` using esp32sim `ffd7092ccf55f0a9a6005c1479d505b5e43479b1`. [Production run](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46521891129) · [Release](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261201-ec8ea932)

The HTTPS manifest SHA-256 was `aaf69c801a748e4192e69d3396d3b72ae75286976b517c99eb6f41d05bad0dae` before and after the guest checks. All 2,237 asset lengths and SHA-256 hashes matched the Actions export, with 313,987,720 bytes compared. The esp32sim WASM SHA-256 was `454745a0cf2f374767439e15efd161afd65910a181bbd1229cf2ea3979e927ea`. Release archive SHA-256 `bdf90e953ffbf20481ea647f214f1395efe4d61bc565cb194e59fda391362b83`.

| Hosted gate lane | PASS | FAIL | NOT RUN |
| --- | ---: | ---: | ---: |
| Required | 51 | 0 | 0 |
| Frozen QEMU-WASM diagnostics | 62 | 1 | 0 |

- `paperdiy/uiflow-editor` FAIL

Live virtual-device validation exercised both affected browser boards on their default esp32sim paths. CoreS3 passed the original Arduino display and touch probes and official stock UIFlow2. Cardputer-ADV passed the original Arduino display, keyboard and button probes and official stock UIFlow2. Two additional composed workbench guests passed cross-site editor Run, guest touch or matrix keyboard input, Interrupt, standalone reopen and Worker shutdown. The evidence includes inputs, firmware and frames from those sessions.

[HTTPS integrity and live guest receipts](evidence.summary.json)

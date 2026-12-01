# Browser workbench Pages release

The standard production workflow deployed main `1de299be0b8bc884e987934aa7147dd4653a1137` using esp32sim `077b318dbc2828c720c8963766430de3668f7a02`. [Production run](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46555946892) · [Release](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261201-1de299be)

The HTTPS manifest SHA-256 was `e3bdfd2b9c086ed2b7eb43e99391561710c68f30c33c4ec4a3a5c8290c78c8d4` before and after the guest checks. All 2,240 asset lengths and SHA-256 hashes matched the Actions export, with 314,048,449 bytes compared. The esp32sim WASM SHA-256 was `90c9a4c8e1cae71ce2207cc7b89291299e27604df925bc78ea3d3844c3d086de`. Release archive SHA-256 `fdb93b3c8fbf17e764551318ee4e996c6bfd9802461230bb04cd513d3a3dc0fa`.

| Hosted gate lane | PASS | FAIL | NOT RUN |
| --- | ---: | ---: | ---: |
| Required | 52 | 0 | 0 |
| Frozen QEMU-WASM diagnostics | 66 | 3 | 0 |

- `stackchan/uiflow-buttons/default` FAIL. Newly observed on frozen QEMU-WASM. The original button observer received a session-changed error after code execution ended. Chromium reported zero surviving Workers.
- `cores3/fixed/stock-reference` FAIL. Newly observed on frozen QEMU-WASM. The guest missed actual-cores3-lvgl-ready. An earlier failure of this stock case occurred at its PIR assertion.
- `stackchan/fixed/default` FAIL. Known frozen QEMU-WASM timeout family. QMP qom-get timed out. The prior release passed this fixed case, and an earlier frozen StackChan UIFlow editor check reported the same QMP timeout.

All three failures were non-blocking frozen QEMU-WASM diagnostics. The required esp32sim checks passed for StackChan probe, continuous servo, UIFlow editor, UIFlow buttons and body touch, and for CoreS3 display, touch and stock UIFlow2.

Live virtual-device validation exercised both affected browser boards on their default esp32sim paths. CoreS3 passed the original Arduino display and touch probes and official stock UIFlow2. Cardputer-ADV passed the original Arduino display, keyboard and button probes and official stock UIFlow2. Two additional composed workbench guests passed cross-site editor Run, guest touch or matrix keyboard input, Interrupt, standalone reopen and Worker shutdown. The evidence includes inputs, firmware and frames from those sessions.

The browser-default rollout also passed live AtomU and Atom Echo button and RGB checks, silence and injected microphone capture, and Atom Echo speaker PCM. AtomS3R changed the guest frame marker. StickC Plus2 passed its stock display and composed button, RTC, IMU and buzzer cases. Cardputer K132 registered all 56 keys through both the browser keyboard and the model pointer. All Workers closed.

[HTTPS integrity and live guest receipts](evidence.summary.json)

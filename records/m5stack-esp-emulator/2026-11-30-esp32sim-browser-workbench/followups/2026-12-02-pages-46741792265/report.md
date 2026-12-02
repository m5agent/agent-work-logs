# Browser workbench Pages release

The standard production workflow deployed main `e4ad5e2b16719966c9fce6aa3bca7fd5da5df9c7` using esp32sim `22e198350d26498d38f29fc63ecbf55ee8040dfd`. [Production run](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46741792265) · [Release](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261202-e4ad5e2b)

The HTTPS manifest SHA-256 was `a02d78347a414a0c705425bf71d439a6849e0940c1030c9fa5d5462887680dad` before and after the guest checks. All 2,259 asset lengths and SHA-256 hashes matched the Actions export, with 324,028,033 bytes compared. The esp32sim WASM SHA-256 was `cb1c4c43a04d81812f6e36ba7c67cb3215bf3d7f2c918d7604b8f75081cd5ab2`. Release archive SHA-256 `ad05ce8bb978e78ca0f3a50e52570ccc8d20d530dcdf7305d9b041ee99fde40c`.

| Hosted gate lane | PASS | FAIL | NOT RUN |
| --- | ---: | ---: | ---: |
| Required | 50 | 0 | 0 |
| Frozen QEMU-WASM diagnostics | 68 | 4 | 0 |

- `stackchan/uiflow-editor/default` FAIL. Frozen QEMU-WASM. The guest editor reported an incomplete device session during replay. The required esp32sim case passed.
- `papers3/uiflow-editor/default` FAIL. Frozen QEMU-WASM. A MicroPython UART reply timed out. The required esp32sim case passed.
- `paperdiy/uiflow-editor/default` FAIL. Frozen QEMU-WASM. A MicroPython UART reply timed out. The required esp32sim case passed.
- `paperdiy/uiflow-buttons/default` FAIL. Frozen QEMU-WASM. The guest panicked while booting the input observer. The required esp32sim case passed.

Live virtual-device validation exercised both affected browser boards on their default esp32sim paths. CoreS3 passed the original Arduino display and touch probes and official stock UIFlow2. Cardputer-ADV passed the original Arduino display, keyboard and button probes and official stock UIFlow2. Two additional composed workbench guests passed cross-site editor Run, guest touch or matrix keyboard input, Interrupt, standalone reopen and Worker shutdown. The evidence includes inputs, firmware and frames from those sessions.

The browser-default rollout also passed live AtomU and Atom Echo button and RGB checks, silence and injected microphone capture, and Atom Echo speaker PCM. AtomS3R changed the guest frame marker. StickC Plus2 passed its stock display and composed button, RTC, IMU and buzzer cases. Cardputer K132 registered all 56 keys through both the browser keyboard and the model pointer. All Workers closed.

CoreMatrix booted official UIFlow2 v2.5.4 through its unforced browser route. The TM1680 guest display matched all 256 pixels for the stock 36-pixel cross, nine USB REPL and button frames, and the 38-pixel quickstart. Its Worker closed. All 36 admitted board links selected esp32sim by default. The separate frozen QEMU-WASM diagnostic in Actions recorded PASS.

[HTTPS integrity and live guest receipts](evidence.summary.json)

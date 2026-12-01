# Browser workbench Pages release

The standard production workflow deployed main `e7e2be253a264ba648d2f0e7806c10e8b71d4a0f` using esp32sim `d1c930adffaa8d94d03856eb0276df17da668002`. [Production run](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46679872589) · [Release](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261201-e7e2be25)

GitHub could not assign either macOS runtime-build job in the [first attempt](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46679872589/attempts/1). The build and deploy jobs were skipped. The successful retry used the same source and runtime pin.

The HTTPS manifest SHA-256 was `75b2f0b1582130efa3b211cc4c46baca385fec78433d0536f970aa45ef69afa4` before and after the guest checks. All 2,251 asset lengths and SHA-256 hashes matched the Actions export, with 315,209,519 bytes compared. The esp32sim WASM SHA-256 was `830bb456126ef7176b2d81a19c5d7332f93067975138464a298e748d1280cdab`. Release archive SHA-256 `690718ca92bb98606ee8afa83ffb66a480a1b0a375d56b0e1a1c9210af7fa4c0`.

| Hosted gate lane | PASS | FAIL | NOT RUN |
| --- | ---: | ---: | ---: |
| Required | 50 | 0 | 0 |
| Frozen QEMU-WASM diagnostics | 70 | 2 | 0 |

- `atom-lite/uiflow-buttons/default` FAIL. Frozen QEMU-WASM. The guest timed out while observing the button pressed state. The required Atom Lite esp32sim probe passed.
- `cores3/fixed/wallclock-candidate` FAIL. Frozen QEMU-WASM. The wall-clock candidate missed actual-cores3-lvgl-ready. The required CoreS3 esp32sim display, touch and UIFlow checks passed.

Live virtual-device validation exercised both affected browser boards on their default esp32sim paths. CoreS3 passed the original Arduino display and touch probes and official stock UIFlow2. Cardputer-ADV passed the original Arduino display, keyboard and button probes and official stock UIFlow2. Two additional composed workbench guests passed cross-site editor Run, guest touch or matrix keyboard input, Interrupt, standalone reopen and Worker shutdown. The evidence includes inputs, firmware and frames from those sessions.

The browser-default rollout also passed live AtomU and Atom Echo button and RGB checks, silence and injected microphone capture, and Atom Echo speaker PCM. AtomS3R changed the guest frame marker. StickC Plus2 passed its stock display and composed button, RTC, IMU and buzzer cases. Cardputer K132 registered all 56 keys through both the browser keyboard and the model pointer. All Workers closed.

CoreMatrix booted official UIFlow2 v2.5.4 through its unforced browser route. The TM1680 guest display matched all 256 pixels for the stock 36-pixel cross, nine USB REPL and button frames, and the 38-pixel quickstart. Its Worker closed. All 36 admitted board links selected esp32sim by default. The separate frozen QEMU-WASM diagnostic in Actions recorded PASS.

[HTTPS integrity and live guest receipts](evidence.summary.json)

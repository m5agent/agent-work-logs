# Browser workbench Pages release

The standard production workflow deployed main `5980404495e86d6a4b1d2786cc31542f701e8ff2` using esp32sim `d9b9e92bfc924aa2ac10ea540f516a3893fa96c8`. [Production run](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46632795639) · [Release](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261201-59804044)

The HTTPS manifest SHA-256 was `a84fbfc3ade84cafa4c51ea98350e305c81db19d8181ec0d7966d7d6f6725de3` before and after the guest checks. All 2,245 asset lengths and SHA-256 hashes matched the Actions export, with 314,912,535 bytes compared. The esp32sim WASM SHA-256 was `25f6ff561be80e494aa8c245fa38d28207708a99e75c89215577b4d3b0e7ce8e`. Release archive SHA-256 `4a9a3e6981aa6cc35f3d56e035cbe260dba2c97cf94096ed245869a5baf07af1`.

| Hosted gate lane | PASS | FAIL | NOT RUN |
| --- | ---: | ---: | ---: |
| Required | 50 | 0 | 0 |
| Frozen QEMU-WASM diagnostics | 70 | 2 | 0 |

- `stackchan/stackchan-body-touch/default` FAIL. Frozen QEMU-WASM. Body-touch observation ended with a session-changed error and an undefined apply bridge. The required esp32sim body-touch check passed.
- `paperdiy/uiflow-editor/default` FAIL. Frozen QEMU-WASM. The editor missed the UTF-8 same-guest source marker. The required esp32sim editor check passed.

Both failures were non-blocking frozen QEMU-WASM diagnostics.

Live virtual-device validation exercised both affected browser boards on their default esp32sim paths. CoreS3 passed the original Arduino display and touch probes and official stock UIFlow2. Cardputer-ADV passed the original Arduino display, keyboard and button probes and official stock UIFlow2. Two additional composed workbench guests passed cross-site editor Run, guest touch or matrix keyboard input, Interrupt, standalone reopen and Worker shutdown. The evidence includes inputs, firmware and frames from those sessions.

The browser-default rollout also passed live AtomU and Atom Echo button and RGB checks, silence and injected microphone capture, and Atom Echo speaker PCM. AtomS3R changed the guest frame marker. StickC Plus2 passed its stock display and composed button, RTC, IMU and buzzer cases. Cardputer K132 registered all 56 keys through both the browser keyboard and the model pointer. All Workers closed.

CoreMatrix booted official UIFlow2 v2.5.4 through its unforced browser route. The TM1680 guest display matched all 256 pixels for the stock 36-pixel cross, nine USB REPL and button frames, and the 38-pixel quickstart. Its Worker closed. All 36 admitted board links selected esp32sim by default. The separate frozen QEMU-WASM diagnostic in Actions recorded PASS.

[HTTPS integrity and live guest receipts](evidence.summary.json)

# CoreS3 documentation attachment replays on Pages

Browser-WASM virtual-device validation exercised 26 unchanged CoreS3 originals and 26 detached controls on Pages. Every session closed its Worker after the expected outcome. [Release](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261201-e7e2be25) · [Host PR](https://github.com/m5agent/m5stack-esp-emulator/pull/355)

Host `e7e2be253a264ba648d2f0e7806c10e8b71d4a0f`, fork `d1c930adffaa8d94d03856eb0276df17da668002`, WASM `830bb456126ef7176b2d81a19c5d7332f93067975138464a298e748d1280cdab` and CoreS3 UIFlow2 v2.5.3 Workbench Flash `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`. The live manifest `75b2f0b1582130efa3b211cc4c46baca385fec78433d0536f970aa45ef69afa4` matched before and after the guest checks.

- Laser TX, MIDI, Synth and ASR passed on their UART routes. The Battery and PPS Modules produced the expected I²C readbacks, and RS232 delivered both input lines on UART1 RX.
- The SIM7020 Unit and Module and SIM7028 Unit subscribed to the restricted MQTT peer. The guest drew `M5001` and `M5022`, and the UART socket delivered 9, 29 and 49 cumulative bytes.
- The SIM7028 legacy source uses a missing v2.5.3 method at line 30. The SIM7028 HTTP source places Send outside the portrait view at line 99. Its original emitted zero POSTs. A landscape-only control sent one POST and consumed a 150-byte response.
- The BLDC Driver reached 300 RPM through its modeled I²C register commands. The HBridge reversed direction at 1,000 Hz. The M-Bus DC Motor read signed encoder steps, and the Fan stopped and resumed with the expected feedback.
- The LCD original drew onto the modeled Port A RGB565 panel. The ECG original drew waveforms and 72 BPM and 105 BPM after receiving two 88-byte UART bursts. Both attached guests were checked against stock-only detached sessions.
- RF433T used routed GPIO9 RMT symbols, Finger enrolled and matched a synthetic sample using UART1, and the PDM recording reproduced the 733 Hz input on the browser speaker. The detached PDM run played silence.
- ImagePlus fetched the pinned 1,012-byte fallback, imported it into guest LittleFS and rendered all 1,024 pixels with a maximum channel difference of 6. The HTTPS image path remains pending a controlled peer.

The same release passed the two MQTT Units, SX1276 receive, Weight, both Zigbee originals and LabelPlus. LabelPlus drew three controlled HTTP replies. The unchanged SX1276 sender had no send call at line 42. The unchanged UHF original selected the Reserved bank for an EPC mask at line 27. The targeted diagnostic controls and the detached runs exercised the same controllers.

The separate Cardputer ADV workbench probe drove GPIO38 high, low and high. Its lit-pixel counts were 32,400, 0 and 32,400, and the restored frame hash matched the initial frame.

[Original source, firmware, controller and frame receipts](evidence.summary.json)

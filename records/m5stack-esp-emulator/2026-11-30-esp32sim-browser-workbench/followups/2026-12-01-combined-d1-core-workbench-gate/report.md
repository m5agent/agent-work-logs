# Combined CoreS3 workbench fixture gate

Browser-WASM virtual-device validation ran 19 unchanged CoreS3 Python originals with their 19 detached controls. Four earlier OLED pairs exercised the same display code. All 46 sessions closed their Workers. Host `f8c0a0999649c1d777981dc1b92aace61dc1af3d` based on `e4e612359989792031e8ccb9eee1cdeb6f12f1f6` pinned fork `d1c930adffaa8d94d03856eb0276df17da668002` and WASM `830bb456126ef7176b2d81a19c5d7332f93067975138464a298e748d1280cdab`. The exact site manifest was `8cd009328e6d2ccc69fad977f296a3041a95f3b2aaecf0e0596cb79a0e9aa92c`. Each CoreS3 session used UIFlow2 v2.5.3 Flash `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.

- Laser TX, MIDI, Synth and ASR used the UART controller. Battery, PPS and RS232 returned the configured values through I²C or UART. The three NB-IoT MQTT originals consumed messages from their session peers.
- The two Port A motor Units and two M-Bus Modules showed their programmed motor or fan behavior through the I²C controller and the original guest screens.
- The LCD Unit original read identification and drew onto the modeled RGB565 panel. Its detached session reported the missing device. The ECG original showed 72 BPM and 105 BPM after receiving two 88-byte bursts through UART1. Its detached session had no fixture state.
- RF433T delivered two GPIO9 RMT packets. Finger enrolled and matched the synthetic sample over UART1 and rejected another sample. PDM reproduced the 733 Hz input at the browser speaker while the detached guest played silence.
- ImagePlus imported the pinned 1,012-byte PNG into LittleFS. All 1,024 pixels matched within 6 channel values. The guest HTTPS image request remains pending.
- Cardputer ADV GPIO38 produced 32,400, 0 and 32,400 lit pixels. The first and restored frame hashes matched.

The workbench reproduced the NB-IoT2 legacy API and HTTP layout issues. The landscape-only diagnostic sent one POST and consumed a 150-byte response.

The same export ran 20 MQTT, SX1276, Weight, Zigbee, UHF-RFID and LabelPlus scenarios. It also passed three Cardputer-ADV and three CoreS3 radio pairs. All of their Workers closed.

The host ran 2,616 tests with 11 skips and passed all four validators, the Node contracts and the scope check. Hosted and physical hardware replays were NOT RUN.

[Exact firmware, source, controller and frame receipts](evidence.summary.json)

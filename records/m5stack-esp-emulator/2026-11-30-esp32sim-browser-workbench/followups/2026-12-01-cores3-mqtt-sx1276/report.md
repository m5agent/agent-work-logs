# CoreS3 MQTT UART Units and LoRa868 SX1276 Module

The CoreS3 browser workbench reproduced two MQTT originals, the LoRa receiver original and the LoRa sender source defect. Virtual-device validation used host `40967a19c46cd6a8b1efc0738ffc599913a8f686`, fork `877484e80f83371118305c457f0da70616ea75e9`, WASM `34e008a65455e4eaa7282edc0a508a625214d50b7b7a5fde4142c151c56fa7b4`, export `792baa6953c64e7fcda68fa2c978b21a4806bc66e7469dc86f7275247ae52730` and UIFlow2 v2.5.3 Flash `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.

- MQTT Unit and MQTTPoE Unit reached their isolated UART1 AT peers at 9,600 baud. Each saved and restored its subscription through `AT+RESET`, then printed `M5-MQTT-A` and `M5-MQTT-B`. Without the Unit, `AT` timed out and the sample was rejected. All three earlier NB-IoT pairs passed on the same export.
- The unchanged LoRa receiver accepted two packets sent through the modeled SX1276 SPI FIFO and DIO0 IRQ. Its display showed `M5-LINK 2`. There were no deliveries before pairing or after disconnect. The original sender updated its counter but the modeled transmitter stayed at zero. Its loop only updates the text at line 42. The diagnostic sender added one send call and enabled the receiver check. Both detached originals reported silicon version 255. [Sender original](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/module/lora/cores3_lora868_tx_example.py#L42)

The first MQTT guest replay printed both messages but logged a startup AT error. The corrected fixture restores the saved subscription at reset. The first SX1276 receiver handled two IRQs yet the second displayed payload was blank. The corrected device appends successive received packets at the FIFO write cursor, independent of the host read pointer. All 15 sessions in the final gate closed their Workers.

On the same export the CoreS3 M-Bus and Cardputer-ADV CAP regression pairs passed for CC1101, LoRa1262 and LoRa868. Each pair shut down both browser Workers.

The fork passed 2,099 workspace tests, both Clippy lanes, four sentinels, CoreS3 15/15, ADV 11/11 and Tab5 25 PASS. Tab5 also had the known Speaker source defect and two unavailable original examples. The host ran 2,606 tests with 11 skips, four validators, Node contracts and scope review. Pages and physical RF validation were NOT RUN.

[Exact original source, firmware, controller and frame receipts](evidence.summary.json)

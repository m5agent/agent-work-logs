# Workbench examples for Unit 8Servos, ACSSR, EasySocket and CAP GPS

Chromium virtual-device validation ran the original examples on the
CoreS3 UIFlow2 v2.5.3 workbench firmware
`b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`
and Cardputer-ADV UIFlow2 v2.5.3 workbench firmware
`b6255f6af5ad10236380eae09a76b44ca174b5c4de391aef16413bdc590952bd`.

| Original | Guest and controller outcome |
| --- | --- |
| CoreS3 8Servos Servo and RGB | The original LCD shows 8Servos Unit. On Port A I²C the guest alternates channels 3 and 7 at 45° and 150°, and in the RGB example it cycles channel 0 through red, green and blue register values. The plain controller returns a missing Unit. |
| CoreS3 ACSSR Modbus RTU | A Port C UART2 reply establishes firmware version 1. Guest touch changes LCD Off, On, Off, coil false, true, false and the relay's RGB565 register. The detached original reports a missing relay. |
| CoreS3 EasySocket Server | The guest accepts the controlled local client, logs M5-EASY-A and M5-EASY-B and updates the LCD for each delivery. The detached control rejects messages and retains the frame. |
| CoreS3 EasySocket Client | Opens the local TCP connection. The original draws Send outside its 240 by 320 screen. Classified DOCS-DEFECT. A rotation-only diagnostic variant can send a touchscreen-entered character through the same connection. |
| Cardputer-ADV LoRa1262 and LoRa868 CAP GPS | The guest decodes both controlled position messages through the existing CAP UART2 path and displays latitude, longitude, and UTC. Detached cards refuse the same input and retain their frames. |

The CoreS3 original Modbus RTU, Modbus TCP, plain TCP, MQTT and WLAN
regression groups passed. The initial local export lacked the CAP pairs'
source fixtures. The production-shaped export provided their approved
source assets and all three Cardputer-ADV CAP radio pairs passed on
esp32sim. The pair controls include isolation before pairing and after
disconnect. All tested browser Workers closed.

The native release workspace, both Clippy lanes and four sentinels
passed. CoreS3 passed 15/15 and Cardputer-ADV 11/11. Tab5 passed 25,
retaining one source defect and two unavailable originals. The host
passed 2,605 Python tests with 11 skipped, Node contracts and the four
validators.

To reproduce, export the host and pinned browser runtime recorded in the
receipt. Load the matching original source using each preset. For the
detached controls, start a plain instance of the same board and run the
same source. The [result summary](evidence.summary.json) records original
source hashes, input controls, guest and data-plane outputs, firmware,
runtime, cleanup and native regression outcomes.

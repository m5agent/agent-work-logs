# CoreS3 Grove PWM, GPIO and ADC examples

Virtual-device validation used host `fd6ebd7e5e2cd7c5540cbce77b7e0f15213c391a`, fork `077b318dbc2828c720c8963766430de3668f7a02`, WASM `90c9a4c8e1cae71ce2207cc7b89291299e27604df925bc78ea3d3844c3d086de` and stock UIFlow2 v2.5.3. Each original ran in a dedicated browser session with its own attachment.

| Original | Controller and guest result |
| --- | --- |
| Servo180 | GPIO9 LEDC output changes from 1,154.80 to 2,500.04 µs at 50 Hz. |
| Servo360 | Clockwise, Stop and counterclockwise produce 998.55, 1,499.05 and 1,999.54 µs on GPIO2 at 50 Hz. A guest touch scroll reveals the counterclockwise control. |
| Key Unit | The active-low GPIO8 input changes the original guest label from released to pressed and back. The GPIO9 SK6812 colors change from black to RGB 10/0/20 to 5/20/0. |
| Fader Unit | For ADC8 raw 512, 2,304 and 3,584, the guest displays 0.491, 2.128 and 3.086 V and 8,194, 36,873 and 57,358. The controller captures the GPIO9 LED strip output. |
| FlashLight Unit | The original produces repeated GPIO9 high pulses lasting 220,003 and 220,002 µs. |

All detached controls hid their attachment lane. The ten original sessions closed their Worker on Stop. The first Servo360 attempt missed the Stop touch. A separate run observed the controller returning to 1,499.05 µs after a longer hold. Physical servo movement, light output and ADC accuracy remain unmeasured.

The native gate passed 2,078 workspace tests, both Clippy lanes, four sentinel groups, CoreS3 15/15 and Cardputer-ADV 11/11. Tab5 recorded 25 PASS, one known Speaker source defect and two entries without independent original scripts. The exact browser export passed four USB Module controls, six Port A I²C controls and three paired sessions each on the CoreS3 M-Bus and ADV CAP radio paths. The host suite ran 2,605 tests with 11 skips. Node contracts and four repository validators passed.

Production Pages replay is pending. [Source hashes and controller receipts](evidence.summary.json)

# Core P4X native Port A Joystick2

The Unit inventory was missing the Core P4X host entry. The official Core P4X
pin map assigns PORT.A SDA to GPIO18 and SCL to GPIO16. The pinned esp32sim
CLI attaches I²C Units to the two P4 controllers. The GPIO matrix selects the
controller pins and the I²C bus matches peers by that pair.
[Official pin map](https://docs.m5stack.com/en/core/CoreP4X#pinmap)
[Pinned setup](https://github.com/m5agent/esp32sim/blob/334b8fcb98963e692a5d05c775e2b76b053ed0df/cli/src/lib.rs#L933-L950)
[Pinned GPIO matrix path](https://github.com/m5agent/esp32sim/blob/334b8fcb98963e692a5d05c775e2b76b053ed0df/esp32p4/src/periph.rs#L763-L782)

The platform adds the connector, admits Joystick2 through native Device Service,
and registers the device-local case. A regression test requires runtime devices
to have a Unit host entry or an explicit exception.

The Arduino Wire probe used I²C0 at 100 kHz. The detached guest received a NACK
from address 0x63. The attached guest read the mapped axis registers and
active-low button, obtaining 1234, −2345 and 0. Both sessions produced evidence
ZIPs and stopped with history retained. The first detached capture omitted
controller telemetry because the evidence request lacked the telemetry include.
The corrected run collected it for both sessions.

The [summary](evidence/virtual-device-summary.json) binds firmware, runtime,
ROM, input registers, observed serial markers, and evidence digests. The
firmware, full ZIPs and raw logs are omitted. The checked-in probe and runner
reproduce the observations. A revert of the platform commit rolls back the
catalog and admission change. Browser guest attachment, other Units, physical
hardware, Grove power switching and display rendering were outside the probe.

[Reproduction](https://github.com/m5agent/m5stack-esp-emulator/blob/850052a5646e98931905b5fe911a0874acaa59cb/tests/firmware/corep4x/README.md#native-port-a-joystick2)

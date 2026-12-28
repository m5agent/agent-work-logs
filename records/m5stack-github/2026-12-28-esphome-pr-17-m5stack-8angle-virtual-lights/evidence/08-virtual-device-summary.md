# Virtual-device validation summary

Device Service profiles checked live on 2026-12-28:
- `cores3`: supported=true, creatable=true, backend_ready=true, runtime=esp32sim.
- Unit catalog `8angle` (Unit 8Angle, U154): implemented; address 0x43; I2C register file with
  ADC12 0x00..0x0F, ADC8 0x10..0x17, switch 0x20, 9x SK6812 RGBA at 0x30..0x53, fw 0xFE;
  esp32sim hosts include cores3. Model inputs are synthetic fixtures.

Probe firmware: code/angle8-cores3.yaml compiled to `firmware.factory.bin`, SHA256
`60ff5a61550fff24b887787bb2649cee69191f8a8451a6ab89e143e8f3e24be4`, size 320080 bytes.
Both sessions used `cores3` esp32sim and mounted one `8angle` Unit on `port-a`
(SDA GPIO2, SCL GPIO1, address 0x43).

## Session ON
- Initial: switch-pressed=true, ADC12 `[4095, 3071, 2048, 1024, 0, 1365, 2730, 3412]`,
  ADC8 `[255, 191, 128, 64, 0, 85, 170, 213]`.
- Boot dump: `M5Stack 8Angle virtual light mode`, `Address: 0x43`,
  `M5Stack Unit 8Angle virtual lights: Update interval: 50 ms`.
- Probe direct I2C readback: `sw=1 adc12_0=4095 ok=11 rgb0=00000000 okr=1` (repeated).
- Component publications on channels 1..8: states/brightness
  `0/0.000, 1/0.250, 1/0.500, 1/0.750, 1/1.000, 1/0.670, 1/0.330, 1/0.170`.
  This matches `100 - (raw*100+2047)/4095`.
- At 8 s the probe requested remote turn-on on channel 1 with brightness 0.37 (transition 0):
  `LIGHT_EVT ch1 on=1 bri=0.370`, `REMOTE_TURNON ch1 on=1 bri=0.370`, and 2 s later
  `AFTER_ACTION ch1 on=1 bri=0.370 ch4 on=1 bri=0.750`; repeated `STATES` confirmed the remote
  brightness persisted while physical ADC input was unchanged.
- RGB register readback stayed `00000000` throughout (no RGB LED writes).

## Session OFF
- Initial: switch-pressed=false, same ADC12/ADC8 fixtures.
- Component publications before any request: all channels off (`0/1.000` default restore state).
- Probe readback: `sw=0 adc12_0=4095 ok=11 rgb0=00000000 okr=1`.
- At 8 s remote turn-on on channel 1 with brightness 0.37 was requested:
  `LIGHT_EVT ch1 on=0 bri=0.370` twice, `REMOTE_TURNON ch1 on=0 bri=0.370`,
  and 2 s later `AFTER_ACTION ch1 on=0 bri=0.370 ch4 on=0 bri=1.000`;
  both remote and current state remained off, so the switch interlock rejected the request.
- RGB register readback stayed `00000000` throughout.

Serial evidence (ANSI-stripped):
- ON:  06-session-on-serial.log, SHA256 276942328f9acc57dfbf773d121480fb7f06e7574703c23bd7431ec0f0aa20d3, 6370 bytes
- OFF: 07-session-off-serial.log, SHA256 a629c61df82d6c71d97da2b8446096ce12939a9e0955cafe9d609c222de9aa17, 6055 bytes

Boundary: esp32sim Unit inputs are fixed at session creation; knob/switch values are creation-time
fixtures, not live electrical edges. I2C read failures, retry/recovery, and invalid switch/ADC values
were not injectable through the virtual Unit fixture; those paths are covered only by the host C++ unit test.

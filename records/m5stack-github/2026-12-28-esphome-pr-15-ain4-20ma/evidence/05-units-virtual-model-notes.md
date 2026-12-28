# Device Service virtual Unit model notes

Device Service Unit catalog `ain4-20ma` (U162) is implemented for esp32sim hosts; for `atoms3r`
`host_admission` admits port `custom` (pins yellow=2, white=1).

Model behavior observed during this review:

- Inputs are frozen at session creation: `current-ma` (4..20), `cal-ma` (4..20), `adc-raw`
  (0..65535), `fw-version` (0..255).
- Register reads modeled: 0x00 raw ADC (uint16 LE), 0x20 current as round(clamp(current-ma,4,20)*100)
  (uint16 LE), 0x30 calibration (uint16 LE), 0xFE firmware version, 0xFF I2C address.
- Writes modeled: 0x30 calibration value accepted; 0xFF address change accepted if address free.
- `GET /sessions/{id}/units` on esp32sim reports unit state unavailable through QOM
  ("esp32sim Unit state is observable through guest I2C"); therefore calibration write readback
  was proved by a guest firmware interval lambda reading register 0x30 directly, not by QOM state.
- Model does not model channels 1..3 (0x02/0x22/0x32/0x34 etc.), 4-20 mA electrical/accuracy/
  isolation behavior, or Unit flash retention. Current fixture is clamped to 4..20 mA, so the
  component's below-3.6 mA and above-30 mA warnings could not be triggered on the model.

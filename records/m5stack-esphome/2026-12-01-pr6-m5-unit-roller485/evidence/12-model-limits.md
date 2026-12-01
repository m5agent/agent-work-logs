# Virtual Unit model and its limits

The local Device Service advertises the Roller485 Unit as:
`runtime.status=implemented`, `hosts=["cores3"]`, `model_completeness=partial`,
admitted on `port-a` only (query `GET /api/v1/units?device_id=cores3`).
The host-device profile used was `cores3` (`runtime=qemu`, 16 MB flash).

What the model provides:

- I2C 0x64 register file for the control/status/target/readback registers used
  by this component, including the 0x00..0x0F block, 0x20/0x30/0x40/0x50/0x80
  blocks, VIN/temp/encoder and the readbacks.
- QOM properties for `mode`, `target-speed-rpm`, `target-position-deg`,
  `motor-output`, `system-state`, `fault`, `encoder-pos`, actual speed/position,
  current, VIN, temperature, I2C address and transaction/byte counters.
- Writes to `0x0F` stall protection and `0x00` motor output; reads of the same
  bytes reflect the writes.

What it does not provide (so these stay NOT RUN / PARTIAL):

- No FOC motor, load, stall-trip or thermal physics. The actual-speed,
  actual-position and current readbacks stay at their fixture values, so the
  sensor scaling beyond the 0/12 V/30 deg C defaults is covered only by the host
  tests.
- No QOM property or input for the RGB bytes/mode, so LED evidence comes from the
  guest's own raw register read-back in `09-register-decoded.md` plus the host
  tests, not from a `units` property.
- `fault`/`system-state` are output-only; the effect of the 0x0B stall-reset write
  could not be observed because the model does not expose a way to inject a
  fault. The host test `ResetStallWritesOne` covers the write itself.
- The model reports firmware version 3; the public internal-FW source at
  `7216b24` is V4. The register subset used by the component is the same.

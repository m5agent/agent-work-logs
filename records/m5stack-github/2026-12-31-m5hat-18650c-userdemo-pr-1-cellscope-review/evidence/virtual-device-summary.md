# Virtual-device summary

- Device Service live list contained `sticks3` (`creatable=true`, `backend_ready=true`,
  runtime `esp32sim`, machine `m5stack-sticks3`, 135x240 ST7789P3, 8 MB flash).
- Imported the prebuilt merged BIN `9bfb6d46...0351fca3` as a merged firmware for `sticks3` and
  created an `esp32sim` session; session reached `running` and was stopped afterwards.

## Observed on the virtual StickS3

- Bootloader and app boot from the merged image: ESP-IDF `v5.5.4`, project `CellScope`,
  app version `V1.0.0`.
- Serial: `stick_ui: Cell 1, 0 reports, archive 1640 bytes`, `BMI270: Successfully initialized`,
  `stick_ui: BMI270 ready`, `stick_ui: CellScope ready`, `alerts: ES8311 DAC ready`,
  no panic/assert/reboot.
- Injected `button` inputs (A/B taps and B hold) walked the first-use guide:
  language -> 2200 mAh cell capacity -> controls -> save/open monitor -> next page.
- Frames captured (135x240 PNG):
  - onboarding `1ff96b181ff1b47459208aef93b418c565ad98d163b5d6ba5a1988ee2ec98130`
  - monitor `9b683667a4f5fa76cb3835533d3d7ec0e2d44e3c28b31243f727a351a5307d63`
  - trend `73668f759575e033dac6bf57f8c6ebe507558e45bd5f551b96e6b3c3b060009c`
- With no HAT 18650C peripherals modeled on the virtual StickS3, the monitor/trend pages show
  `I2C OFFLINE` and `Waiting for data`.

## Limits

- The `sticks3` esp32sim profile does not model the HAT 18650C V1.1 INA226 (`0x41`) or AW32257
  (`0x6a`) on the HAT I2C bus; the firmware also logs `GPIO 8/0 is not usable` when creating that bus.
  Therefore cell voltage/current readout, charging control, OTG boost, coulomb counting, fuel-gauge
  behavior, resistance/health estimates, calibration and HAT battery history were NOT exercised.
- Orientation/gesture behavior via BMI270 and audible output via ES8311 were not exercised beyond
  driver initialization.
- Physical hardware validation was NOT RUN.

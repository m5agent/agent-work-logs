# angle8_probe

Minimal Arduino sketch used to probe the Unit-8Angle driver over I2C.

- Board FQBN: `esp32:esp32:m5stack_cores3`
- CoreS3 PORT.A pins: SDA=2, SCL=1
- Unit address: 0x43
- Build: `arduino-cli compile --fqbn esp32:esp32:m5stack_cores3 --libraries <M5Unit-8Angle checkout> --output-dir build .`

The sketch reads version, digital input and ADC channels, and performs one LED write. It prints
`PROBE_*` markers at 115200 baud.

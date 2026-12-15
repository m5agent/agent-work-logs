# Virtual-device run summary

- Runtime: local Device Service, `cores3` + `esp32sim`
- Unit attachment: `8angle` on `port-a` (SDA G2, SCL G1), 7-bit address 0x43
- Toolchain: arduino-cli, `esp32:esp32` 3.3.13, FQBN `esp32:esp32:m5stack_cores3`
- Sketch: `code/angle8_probe.ino`

## Fixtures

- `adc12-raw`: `[100, 800, 1000, 1500, 2000, 2500, 3000, 3500]`
- `adc8-raw`: `[10, 20, 30, 40, 50, 60, 70, 80]`
- `switch-pressed`: `true`

## Builds

| build | library | merged bin SHA256 |
| --- | --- | --- |
| PR head | `M5Unit-8Angle @ 3b606e92b143cede2893c36b15b7ea2962548abf` | `3cad6e755e3d866fbe7700772651d1ea1ff17a0bb42c7d63a312ba92755d4b5e` |
| base main | `M5Unit-8Angle @ 54515d5cff26fb1ec6b2bbaab8311883a3a53238` | `1af2f019ac0db9c2b6dc140ba0eb47119005bbdeafb8423e23d956b77c9b7284` |

Both builds produced identical serial output:

```text
PROBE_BEGIN
PROBE_BEGIN_RET=1
PROBE_VERSION=0x01
PROBE_DIGITAL=0x01
PROBE_ADC12_0=100
PROBE_ADC12_1=800
PROBE_ADC12_2=1000
PROBE_ADC12_3=1500
PROBE_ADC12_4=2000
PROBE_ADC12_5=2500
PROBE_ADC12_6=3000
PROBE_ADC12_7=3500
PROBE_ADC8_0=10
PROBE_LED_RET=1
PROBE_DONE
```

Conclusion: the STOP path works against the `8angle` register model. The model does not
distinguish STOP from repeated START, so the bus-sequence difference itself is verified from
source (see `wire-semantics.txt` and `firmware-i2c-excerpts.txt`), not from this run.

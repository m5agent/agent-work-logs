# U233 schematic extraction (encoder front-end)

Source: M5Stack U233 product page, "Unit 4EncoderMotor Driver Schematic PDF"
(`4Encoder_2026_07_08_10_46_52.pdf`, 1 page, retrieved 2026-12-13). Full PDF stored next to
this note as `u233-schematic.pdf`; the crop of the series-resistor area is
`schematic-encoder-inputs.png`.

## Encoder signal path

The schematic has eight encoder nets `E1_A`, `E1_B` ... `E4_A`, `E4_B` and eight MCU nets
`MCU_ENC_M1A`, `MCU_ENC_M1B` ... `MCU_ENC_M4A`, `MCU_ENC_M4B`. Between each pair there is one
1 kOhm series resistor:

| MCU net | Resistor | Connector net | MCU pin |
| --- | --- | --- | --- |
| MCU_ENC_M1A | R15 1K | E1_A | PA6 |
| MCU_ENC_M1B | R18 1K | E1_B | PA7 |
| MCU_ENC_M2A | R19 1K | E2_A | PA4 |
| MCU_ENC_M2B | R20 1K | E2_B | PA5 |
| MCU_ENC_M3A | R21 1K | E3_A | PB7 |
| MCU_ENC_M3B | R22 1K | E3_B | PB6 |
| MCU_ENC_M4A | R23 1K | E4_A | PB9 |
| MCU_ENC_M4B | R24 1K | E4_B | PB8 |

MCU pin mapping from `Unit-4EncoderMotor-Driver/code/APP/Core/Inc/main.h` at firmware commit
`df42898` (M3A = PB7, M3B = PB6, M4A = PB9, M4B = PB8).

There is no resistor from any `E*_A` / `E*_B` net to `MCU_3V3`, `BUS_5V` or GND. The only
components on those nets are the 1 kOhm series parts and the connector pins.

## Motor connectors

J5-J8 are PH2.0-6P. Pinout in the schematic, per connector:

| Pin | Net |
| --- | --- |
| 6 | E*_A |
| 5 | E*_B |
| 4 | BUS_5V |
| 3 | GND |
| 2 | M*- |
| 1 | M*+ |

J5 carries E1, J6 carries E2, J7 carries E3, J8 carries E4. The connector exposes 5 V, not
3.3 V; the board 3.3 V rail (`MCU_3V3`, U5 TPAP7343D-33FS4 output) is internal.

Other 4.7 kOhm / 10 kOhm / 100 kOhm resistors on the page are I2C pull-ups (R2/R3), DRV8837
IN1/IN2 pull-downs (R1/R4/R7/R8/R10-R13), DRV8837 nSLEEP pull-ups (R14/R34/R35/R36), the
VIN divider (R16/R17), and the current/voltage-sense network (R25-R33). None of them touch
the encoder nets.

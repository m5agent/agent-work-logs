# STM32F030C8T6 pin-type and pull-up facts

Source: STM32F030C8T6 datasheet, DocID024849 Rev 1 (linked from the U233 product page),
Tables 11, 15 and 44; retrieved 2026-12-13.

## Pin types of the eight encoder pins (Table 11)

| Pin | I/O structure | Note |
| --- | --- | --- |
| PA4 | TTa | 3.3 V tolerant I/O directly connected to ADC |
| PA5 | TTa | 3.3 V tolerant I/O directly connected to ADC |
| PA6 | TTa | 3.3 V tolerant I/O directly connected to ADC |
| PA7 | TTa | 3.3 V tolerant I/O directly connected to ADC |
| PB6 | FTf | 5 V tolerant I/O, FM+ capable |
| PB7 | FTf | 5 V tolerant I/O, FM+ capable |
| PB8 | FTf | 5 V tolerant I/O, FM+ capable |
| PB9 | FTf | 5 V tolerant I/O, FM+ capable |

## Absolute maximum input voltage (Table 15)

- Input voltage on FT and FTf pins: VSS - 0.3 V to VDD + 4.0 V.
- Input voltage on TTa pins: VSS - 0.3 V to 4.0 V.

With VDD = 3.3 V, the FTf pins are 5 V tolerant; the TTa pins are not (4.0 V maximum).

## Weak pull-up and 5 V condition (Table 44)

- RPU weak pull-up equivalent resistor: min 25 kOhm, typ 40 kOhm, max 55 kOhm.
- Note 3: "To sustain a voltage higher than VDD + 0.3 V, the internal pull-up/pull-down
  resistors must be disabled."

The stock U233 firmware enables the internal pull-up on the interrupt input of each channel
(PA6/PA4/PB7/PB9 in AB mode, PA7/PA5/PB6/PB8 in BA mode), so a 5 V-high encoder signal is
outside the Table 44 condition on that pin even on the FTf channels.

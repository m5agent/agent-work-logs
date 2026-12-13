# U233 product page: encoder specification used in the reply

Source: <https://docs.m5stack.com/en/products/sku/U233> (fetched 2026-12-14; it redirects to
`https://docs.m5stack.com/en/unit/Unit_4EncoderMotor_Driver`).

Relevant rows of the specification table, verbatim:

- MCU: `STM32F030C8T6`
- Communication Interface: `I2C @ 0x24, software-configurable (0x08 ~ 0x77)`
- Encoder: `4-channel AB encoder input, supports 3 ~ 15 PPR`
- Encoder Motor Interface: `4x PH2.0-6P, compatible with 6-wire encoder geared motors / TT geared motors (M+ / M- / GND / 5V / EN_B / EN_A)`

The page has no firmware-update section. Its "Internal Firmware" entry links to
`m5stack/M5Unit-EncoderMotor-Driver-Internal-FW` (the repository analysed here), which contains
sources and release binaries but no updater.

## Why this matters

The 3–15 PPR figure bounds the edge rate: at 15 PPR and 300 rpm a phase produces
15 x 5 = 75 cycles/s, i.e. ~150 edges/s, which is far below anything the internal 25–55 kOhm
pull-up would slow down. It also shows the product is specified for the same class of
push-pull geared motors the reply discusses.

# Protocol cross-check

Sources (checked 2026-12-28 UTC):

- M5Stack UIFlow2 Unit driver: `m5stack/uiflow-micropython` `m5stack/libs/unit/ain4_20ma.py`
  sha256 `970d5f50ba22775ceee04ba1d7efc2173e33c244e151e644a15b7eaf97e532fa`
- M5Stack UIFlow2 Module driver: `m5stack/uiflow-micropython` `m5stack/libs/module/ain4.py`
- M5Stack Arduino library: `m5stack/M5Module-4-20mA` `src/MODULE_4_20MA.{h,cpp}`
- M5Stack internal firmware: `m5stack/M5Module-4-20mA-Internal-FW` `code/4-20mA/Core/Src/main.c`
- Product pages: docs.m5stack.com Unit AIN4-20mA (U162) and Module13.2 AIN4-20mA
- Device Service Unit inventory: `GET /api/v1/units/ain4-20ma?device_id=atoms3r` (protocol catalog snapshot 2026-11-02)

| Item | Official driver/firmware | PR implementation | Match |
| --- | --- | --- | --- |
| I2C address | 0x55 | default 0x55 (`i2c_device_schema(0x55)`) | yes |
| Raw ADC register | 0x00 + 2*channel, uint16 LE | `REG_ADC` 0x00 + 2*channel, LE | yes |
| Current register | 0x20 + 2*channel, uint16 LE, mA*100 | `REG_CURRENT` 0x20 + 2*channel, /100.0 | yes |
| Calibration register | 0x30 + 2*channel, uint16 LE, mA*100, write-then-500ms | `REG_CALIBRATION` 0x30 + 2*channel, LE, 500 ms read pause | yes |
| Firmware version | 0xFE, uint8 | `REG_FIRMWARE_VERSION` 0xFE, uint8 | yes |
| Calibration persistence | Unit firmware recomputes V/A factor in ADC callback and writes to its own flash | Component states no host state, waits 500 ms | consistent |
| Calibration range | Official Unit/Module drivers restrict 4..20 mA | schema/C++ allow 0.01..655.35 mA (register/positive checks only) | difference; reported as non-blocking review observation |

Known documentation conflicts not resolved by the component and not caused by this PR:

- Product page protocol table prints 0xF0 for firmware version/address; driver and internal firmware use 0xFE / 0xFF. PR matches the executable driver/firmware.
- Page describes 12-bit raw ADC while the driver returns uint16 LE; PR publishes raw uint16 unchanged.
- Main MCU naming differs between product page (STM32G030F6P6) and I2C address index (STM32F030).

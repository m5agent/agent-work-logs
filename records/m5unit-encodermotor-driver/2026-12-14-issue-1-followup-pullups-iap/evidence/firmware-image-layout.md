# U233 release image layout and CRC check

Source: `m5stack/M5Unit-EncoderMotor-Driver-Internal-FW` @ `df42898`,
`Unit-4EncoderMotor-Driver/firmware/U233-Unit-4EncoderMotor-Driver-STM32F030C8T6-FW-JYY-V1-20260827_0x8000000.bin`.
The binary itself is **not** stored in this record (binary redistribution is unnecessary); only
facts derived from it.

## File

- size `65536` bytes (`0x10000`), matching the 64 KB STM32F030C8 flash
- sha256 `d9536a0d74b1efa08bbc455e1d793b8e9ef70e864e6e662418aeea81e74120fa`
- filename / header note: application `V1`, dated `20260827`

## Region map

| Address | Content | Evidence |
| --- | --- | --- |
| `0x08000000`–`0x080027FF` | bootloader, 10240 bytes | vector table at 0x0 has SP `0x20002000`, reset `0x08000A79` (inside this range); `bootloader.h` in `firmware/` decodes to exactly these 10240 bytes (`match=True`) |
| `0x080027FF` | bootloader version byte = `0x01` | APP reads it at `BOOTLOADER_VER_ADDR` (`main.h:164`) |
| `0x08002800`–`0x0800F7FF` | application | vector table at 0x2800 has SP `0x20002000`, reset `0x080053F9`; `app_with_flash.h` decodes to 55296 bytes matching `bin[0x2800:0x10000]` |
| `0x0800F7FC`–`0x0800F7FF` | app CRC32, little-endian = `84 D9 2A CC` | bootloader `FW_CRC_ADDR` = `0x0800F7FC` |
| `0x0800F800`–`0x0800FBFF` | erased (`0xFF` in the image) | scanned: 0 non-`0xFF` bytes |
| `0x0800FC00`–`0x0800FFFF` | page 63, runtime config store (erased in the image) | APP `flash.c` uses `STM32F0xx_FLASH_PAGE63_STARTADDR` |

## CRC

The bootloader validates the app before jumping (`compute_fw_crc32()`, `main.c:160-176`):
`My_CRC()` feeds bytes through the CRC peripheral and XORs the result with `0xFFFFFFFF`, over
`FW_LENGTH - 4` = `0xCFFC` bytes starting at `0x08002800`.

Recomputed independently as CRC-32 (poly `0x04C11DB7`, init `0xFFFFFFFF`, reflected, xorout
`0xFFFFFFFF`) over `bin[0x2800:0xF7FC]`: `0x84D92ACC` — equal to the stored word at
`0x0800F7FC`. So the released image is a bootloader + app pair that the bootloader accepts, and
the app occupies `0x08002800`–`0x0800F7FB`.

## Consequences used in the reply

- The bootloader is part of the factory image, not something a user has to install.
- An app-only update cannot overwrite the bootloader: `Write_Code()` returns immediately for
  addresses below `0x08002800` (`main.c:320-323`).
- An update writes 1 KB pages inside the app region; page 63 (config) is outside the app region
  but is still writable by a careless updater, so a correct updater should stop at `0x0800F7FF`.

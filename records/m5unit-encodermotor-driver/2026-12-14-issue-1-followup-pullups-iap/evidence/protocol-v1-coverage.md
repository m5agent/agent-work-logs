# Protocol V1 vs. the IAP commands

Source: `Unit-4EncoderMotor-Driver/protocol/Unit4EncoderMotor-Protocol-V1-CN.pdf`
(11 pages, protocol date 2026-08-27, firmware version V1), text extracted with pypdf.

## Register map coverage

Documented in the register table: `0x20-0x23`, `0x30-0x3F`, `0x40-0x43`, `0x50-0x8C`,
`0x90-0x93`, `0xB0-0xB3`, `0xC0-0xC4`, `0xD0`, `0xD1`, `0xE0-0xEB`, `0xFE` (firmware version),
`0xFF` (I2C address).

Not documented anywhere in the PDF: `0xFB` (peripheral error byte), `0xFC` (bootloader version
byte), `0xFD` (jump to bootloader). A full-text search for `0xFD` and for the bootloader opcodes
`0x06` / `0x77` returns no matches outside the `0x77` upper bound of the address-change range.

## Consequence

The update mechanism exists in the shipped firmware but is not part of the published V1 protocol
and has no host-side tool in the firmware repository. A user cannot currently perform it from
the documentation alone.

# Evidence redaction

The committed matrix, esptool, serial, and QEMU flash logs are derived summaries.
Local executable/output paths, loopback socket endpoints, and virtual MAC values
were removed. All esptool write offsets, `Hash of data verified.`, matrix
statuses, and Core2 boot/touch markers are preserved.

Raw evidence integrity:

- `core2/flash/esptool.stdout`: 1329009 bytes, SHA256 `35c6926f0840fd3cf0528a4f12d7cdfcba33a9e6885345eec9e6317565bba5d9`
- `core2/run/serial.log`: 715 bytes, SHA256 `0a01f43603ff38c09885014b101628561c92886c2c9b047d81916dc622f29836`
- `summary.json`: 23698 bytes, SHA256 `552db64712debb105108d2f11341d410fde332d56b995e9eeebd1d1950b7af4f`

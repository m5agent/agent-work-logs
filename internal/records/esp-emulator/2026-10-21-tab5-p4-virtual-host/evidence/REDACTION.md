# Evidence redaction

The raw emulator evidence is retained only in the temporary validation directory.
The committed files are derived evidence because the raw esptool output contains
a loopback socket endpoint and the emulator's virtual MAC address, and the serial
logs contain CRLF/progress-control whitespace.

Removed or replaced:

- local loopback `socket://` values -> `socket://[local emulator]`
- emulator MAC address -> `[virtual MAC redacted]`
- esptool per-block progress lines retained only as final `Wrote` + `Hash of data verified.`
- serial banners collapsed to boot, firmware, and test markers

No `Wrote` offset or hash-verification line was removed.

Raw evidence integrity:

- `tab5-esptool.stdout`: 697474 bytes, SHA256 `09156af542fcff200b311ff93afbcccfc78c17dfd95cd5078963b31b8185fdb6`
- `tab5-esptool.stderr`: 0 bytes, SHA256 `e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855`
- `tab5-p4.log`: 1074 bytes, SHA256 `b0b969de9ecc8c5ecc2c5ad66fdf321a56228c4c42e7b8397a52146916fa17c3`
- `tab5-c6.log`: 4017 bytes, SHA256 `1b57628287b2cc20b6f942296c30f93b1498feb2f108315b91d4d9e2804d4aea`

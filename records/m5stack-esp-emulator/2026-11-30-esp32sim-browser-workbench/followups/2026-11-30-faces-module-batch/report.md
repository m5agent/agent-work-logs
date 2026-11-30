# CoreS3 FACES III workbench replay

## Virtual-device validation

Chromium 158.0.8127.37 ran all three original CoreS3 FACES III examples
through the workbench loader and stock UIFlow2 v2.5.3 guest. The loader
fetched the official sources at `a61a29409f09f1f4bebae05e15c4bd6dcc4956b6`
and verified exact sizes and SHA-256 digests. The CoreS3 programming image
was `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.

Candidate host `c88b73fc00a1898561df1b53fad3631d89eda3f9`.
Candidate fork `dfa51af4b354039da890dc5bc1cd7c81fc89d0d7`.
Source-built WASM `ccbef59c55119d3e991f3562482f75d4b9019c19fdbb63941dc74fccbca07c18`.
The browser read the export from an ephemeral local HTTP server.

| Exact original | Input | I²C receipt | Guest LCD text |
| --- | --- | --- | --- |
| Calculator3 | `9` | device ID 1, one input read | `Key: 9` |
| Keyboard3 | `K` | device ID 2, one input read, GPIO10 returned high | `Key: K` |
| Gamepad3 | Up press/release, Down press/release | device ID 3, four input reads, GPIO10 returned high | `Key: Up Press`, `Key: Up Release`, `Key: Down Press`, `Key: Down Release` |

A duplicate held Up input was rejected without adding a fifth controller
read. With the same calculator original on the empty bus, the guest
reported `Faces Calculator3 Module not found`. With Keyboard3 installed,
the same original reported `device ID mismatch: expected 0x01, got 0x02`.
All five Workers stopped. The observations cover the normal keyboard,
calculator and active-low gamepad I²C paths. Raw keyboard matrix mode,
keyboard LED effects and electrical behavior are outside the fixture.

## Reproduction

Build the source-pinned esp32sim browser runtime and export the static site
with the LittleFS composer. Select a CoreS3 FACES preset, start, click the
official example loader and Run. Enter `9` or `K` in the respective text
input. In the Gamepad3 preset click each of Up and Down twice. Request
`{"t":"unit-example-state","unit":"faces-module"}` through the Worker to
check the I²C reads, IRQ level and variant. Compare each raw guest LCD
image with the expected text and the hashes in the summary.

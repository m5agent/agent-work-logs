# CoreS3 QRCode Module browser workbench

## Virtual-device validation

The CoreS3 UIFlow2 v2.5.3 programming image was
`b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.
Chromium 158.0.8127.37 ran the four official Python originals through the
browser workbench. The loader fetched the files from the official
`m5stack/uiflow-micropython` tree at
`a61a29409f09f1f4bebae05e15c4bd6dcc4956b6` and verified their lengths and
SHA-256 digests before Run entered the guest REPL.

Candidate host source `039c954caedfe1a1489979c73758e794a9308491`.
Fork `m5/fix-issue-browser-255-qrcode` at
`11ce85da3ed49cbe483f45ff0d3ffc2d493248af`.
The source-built browser WebAssembly SHA-256 was
`b2696ebbf78491823346bf5e5254d4b826850366e13f365a9172cdb94cc9af03`.
The browser fixture used a disposable loopback HTTP server and one guest per
case. This report records a local browser build before Pages publication.

| Mode | Stimulus | Controller result | Observed guest text |
| --- | --- | --- | --- |
| Automatic | Present `M5-QR-2` after Run | Mode 2, wired UART delivered 20 cumulative bytes | `scanning`, `M5-QR-2` |
| Continuous | Present before trigger, press the board power key, present `M5-QR-1`, stop and present again | Rejected before and after scanning, accepted while mode 1 was running | `scanning`, `M5-QR-1` |
| Motion sensing | Present `M5-QR-5` after Run | Mode 5, wired UART delivered 24 cumulative bytes | `detecting`, `M5-QR-5` |
| Pulse | Present before trigger, press the board power key, present `M5-QR-4` twice | Rejected before and after the single armed result, accepted while mode 4 was armed | `stop scan`, `M5-QR-4` |

The unpowered presentation was rejected in every positive case. The unchanged
automatic original on the default CoreS3 profile raised `PI4IOE not found!`.
Each guest LCD was captured after the matching UART bytes were delivered.
The five Workers terminated on Stop. The modeled boundary is the scanner's
decoded bytes, its M-Bus I²C expander and its timed UART path. Optical decoding
and electrical behavior remain outside the fixture.

An earlier candidate wired the guest TX/RX endpoints in reverse. The expander
accepted guest power and trigger transactions while the same official guest
raised `Module13.2 QRCode not found`. The corrected model uses guest GPIO17 TX
and GPIO18 RX. A new source-built runtime replayed all original cases from a
fresh guest.

## Reproduction

On the matching host source, build the esp32sim runtime with
`platform/tools/bootstrap_browser_runtime.py --source-checkout <fork-checkout>`
using the official S3 ROM. Export the browser site with that runtime and its
normal CoreS3 programming profile. In the CoreS3 browser workbench select
each QRCode Module mode, start, click the official example loader and Run.
Focus the device and press the power key for continuous and pulse. Submit the
payload from the table using the module panel. Use Chromium's guest pixel
canvas `#rawFrameCanvas` and the Worker control-protocol
`{"t":"unit-example-state","unit":"qrcode-module"}` to check the LCD and
counters. Start a plain CoreS3 session with the same firmware and run the
original automatic source to reproduce the empty-bus result.

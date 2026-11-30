# CoreS3 Modbus RTU master and slave workbench replay

## Virtual-device validation

Both unchanged CoreS3 Modbus RTU originals ran in the Chromium 158 browser
workbench. The editor loaded official Python at UIFlow2 source
`a61a29409f09f1f4bebae05e15c4bd6dcc4956b6` by byte count and SHA-256.
The guest was CoreS3 UIFlow2 v2.5.3 programming image
`b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.
The local candidate host was `c1f759a85a7f3021bef1fc3edfb58bc4cca34e9e`,
the fork was `8022ed18bc0f3c0cc06284a57c34fd840823634e`, and the source-built
WASM was `7c9e5e8c44f367cfc4fb17cc1027d01bc727b3f2675979c103748a796c772c3c`.

- Master. The RS485 Unit route used UART2 TX GPIO17 / RX GPIO18 at 115200.
  The simulated slave answered eight CRC-valid frames for function codes
  1, 2, 3, 4, 5, 6, 15 and 16. The stock guest printed the replies and updated
  its LCD grid. Register 1000 changed from 258 to 1. With its peer detached, the
  original sent its first read, received no reply, and raised
  `IndexError: list index out of range` in setup at line 134. Both peer
  frame counters stayed at zero.
- Slave. The ISO485 Unit route used UART2 TX GPIO2 / RX GPIO1 at 115200.
  The virtual master read registers 1000–1004, wrote 4660 at 1000, then
  read it back. The guest's first read was 258, 772, 772, 772, 772, and the
  second read was 4660, 772, 772, 772, 772. The exact UART reply data,
  CRC and framebuffer hashes are in the summary. The original displayed
  4660 in its write callback. With its peer detached, the request was
  rejected, counters stayed at zero, and the frame remained unchanged.

All four Workers closed. The full fork regression and hosted Pages replay
are pending integration. These observations cover the modeled data
path from the emulated UART through the unmodified firmware and panel.
Physical RS485 electrical behavior was outside the run.

## Reproduction

Build the source-pinned browser runtime and export the static site.
Choose Modbus RTU Master or Modbus RTU Slave on CoreS3, load the official
example and Run. In the Slave preset use Read, Write, then Read. To
repeat the detached control, send `{"t":"rtu-peer","action":"detach"}`
before Run. The Worker message `{"t":"unit-example-state","unit":"modbus-rtu"}`
returns the CRC-validated frame and counters. For the master, compare
the first unanswered request and the guest's original exception.

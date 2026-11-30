# CoreS3 USB HID device examples and CardKB input

## Virtual-device validation

Chromium 158 ran both unchanged official CoreS3 Python device examples on
UIFlow2 v2.5.3 programming firmware
`b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.
The loader verifies the original source at
`a61a29409f09f1f4bebae05e15c4bd6dcc4956b6`
by size and SHA-256. The local host candidate was
`c6ac09a3be7b4b0a64ed1f53fa382344c21e91ae`, the fork was
`ab5b42636439c3ca4d1efb2dff42c1b7dbd29c85`, and the source-built WASM
was `a1de3e11aa81511b578d22da188d3fe2982071ee8310f5e561ce1ff7cbc1bdf1`.

- Keyboard. The actual guest LCD showed `USB Keyboard`. The virtual host
  enumerated the guest's HID interrupt IN endpoint 0x83 with eight-byte
  max packets. After the idle poll returned no report, a CardKB `a`
  traversed Port A I²C FIFO address 0x5f. The receipt counted one key
  read and the host received `0000040000000000` from the USB controller.
  The original on plain CoreS3 reported `CardKB unit not found in Grove`.
- Mouse. The original LCD showed `USB Mouse`. The idle host poll returned
  no report. A controlled touch moved from (80,100) to (135,128) and
  was released. The modeled USB host received `0100573b00` at the wired
  endpoint, with nonzero movement deltas. The input trace and framebuffer
  hash are in the summary.

Unplugging the virtual host turned off VBUS. Both sessions rejected a
subsequent endpoint poll. The two original programs stopped with
Interrupt, and all three Workers closed on Stop. The full fork gate
and hosted replay are pending. Physical USB behavior was outside the run.

## Reproduction

Export the source-built runtime with LittleFS. Choose USB Keyboard or USB
Mouse on CoreS3, load the official example and Run. Attach the virtual USB
host and poll while idle. Enter `a` with the keyboard preset, or use
the mouse preset's raw guest touch panel for the drag. Poll the guest HID
interrupt IN endpoint and compare the exact reports above. Detach and
verify the negative control. Run the unchanged keyboard source in a
plain CoreS3 session for the separate empty I²C bus control.

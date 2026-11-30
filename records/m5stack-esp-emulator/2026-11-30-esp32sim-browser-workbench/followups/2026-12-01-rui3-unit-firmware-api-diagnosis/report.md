# CoreS3 LoRaWAN RUI3 Unit constructor mismatch on UIFlow2 v2.5.3

The original OTAA, P2P send and P2P receive Python examples all stopped in
their constructor with `ValueError: invalid pin` in a CoreS3 Chromium
virtual-device session. The admitted UIFlow2 v2.5.3 workbench firmware was
`b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.

In the exact 2.5.3 library, the Unit wrapper passes its `debug` boolean as
the fourth positional argument to `RUI3.__init__`. The driver interprets
that argument as the reset GPIO. This reaches `machine.Pin(False, ...)`
before the modem can reply to AT. The pinned docs source tree passes
`debug` by keyword. The issue matrix classifies these three originals
as a UIFlow2 v2.5.3 API mismatch.
[2.5.3 Unit wrapper](https://github.com/m5stack/uiflow-micropython/blob/50e440780492aa847378c7d3477ab912f7063bac/m5stack/libs/unit/lorawan_rui3.py#L14)
· [2.5.3 RUI3 driver](https://github.com/m5stack/uiflow-micropython/blob/50e440780492aa847378c7d3477ab912f7063bac/m5stack/libs/driver/rui3.py#L23)
· [Updated Unit wrapper](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/m5stack/libs/unit/lorawan_rui3.py#L14)

In isolated diagnostic variants, setting the wrapper's fourth positional
value to the driver's no-reset sentinel cleared the pin failure. All
three variants then reached the missing modem response on the empty
UART. Worker cleanup passed in each run. The separate M-Bus Module
example uses explicit numeric UART and reset pins and is outside this
diagnosis.
[Exact original and variant hashes, guest frames, serial, and cleanup](evidence.summary.json)

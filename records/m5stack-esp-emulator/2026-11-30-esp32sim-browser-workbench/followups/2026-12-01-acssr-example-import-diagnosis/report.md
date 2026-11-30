# CoreS3 ACSSR I²C example on UIFlow2 v2.5.3

In a Chromium virtual-device session, the original CoreS3 ACSSR I²C
example reached line 84 and raised `NameError: name 'I2C' isn't defined`.
The workbench used the exact CoreS3 UIFlow2 v2.5.3 programming image
`b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.
The original source SHA-256 was
`ca16aebd728235f08d90790cbd3dcf4465ec688de4537fc05f5ae7f7a881cd2a`.

In a separate run, changing line 8 to `from hardware import I2C, Pin`
let the guest scan the empty Port A bus. It then reached line 86 and
raised `UnitError: AC/DCSSR unit not found in Grove`. Both sessions stopped
and their Workers closed. The exact example has a UIFlow2 v2.5.3 API
mismatch in its wildcard import. The variant establishes how the import
can be corrected on this firmware; the attachment behavior remains
outside that probe.

[Original import](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/acssr/cores3_acssr_i2c_example.py#L8)
· [Original I²C initialization](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/acssr/cores3_acssr_i2c_example.py#L84)
· [Exact runtime, source and serial evidence](evidence.summary.json)

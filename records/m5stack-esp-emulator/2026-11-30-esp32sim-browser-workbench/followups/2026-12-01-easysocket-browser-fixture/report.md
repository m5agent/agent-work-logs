# CoreS3 EasySocket guest peer and original client layout defect

Virtual-device validation used the CoreS3 UIFlow2 v2.5.3 workbench image
`b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`
and source-built WASM
`2b568b6ca12ffa730c4747f9e8dd2791e3452c200de7a0163efb48ae97f42efa`.
The browser candidate bound the original sources to per-session, in-memory
TCP peers on the existing restricted NAT lane.

The original server SHA-256 is
`ea6bf202a796f783c342bf2fb2912fd641db034d4db0eaeaa8d265c01d1aa273`.
After the original accepted the virtual client, two real TCP messages
reached its callback. The guest serial reported both `M5-EASY-A` and
`M5-EASY-B` and the LCD changed for each payload. Without the fixture,
the same input was refused and the guest frame stayed unchanged. The original
server also requests portrait rotation and its rightmost guest controls
are clipped. The receive path ran without those controls.

The original client SHA-256 is
`84c03bc63992fb368113ce32b94f4e0236f39032f9c07942018c6bdcb80b3ece`.
It opened one TCP flow with the modeled server. Its Send button was off
screen. `Widgets.setRotation(0)` selected a 240 by 320 guest layout, which
the guest itself reported after Interrupt. The example placed Send at
x=248. The detached original raised `EHOSTUNREACH`.
[Official client rotation](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/software/easysocket/tcp_client/cores3_simple_client_example.py#L410)
· [Send button layout](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/software/easysocket/tcp_client/cores3_simple_client_example.py#L461)

A one-line diagnostic variant selected rotation 1. The guest could then
enter `q` with its own touch keyboard and press Send. The peer received
the one-byte payload over the real controller path. The variant has its
own recorded hash. The original client stays classified DOCS-DEFECT.

Start the named presets, load the original verified source and run it
through the editor. Compare the guest frame and TCP trace with a fresh
plain CoreS3 session. The [result summary](evidence.summary.json) records
controller inputs, firmware and source identities, serial markers, LCD
hashes, verdicts and Worker cleanup. Hosted replay remains pending.

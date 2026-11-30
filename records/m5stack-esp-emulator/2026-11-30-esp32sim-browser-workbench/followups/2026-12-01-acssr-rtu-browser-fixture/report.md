# CoreS3 ACSSR Unit through Port C Modbus RTU

The exact original Arduino-style UIFlow2 Python example ran in Chromium
on CoreS3 UIFlow2 v2.5.3 workbench firmware SHA-256
`b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.
The example SHA-256 was
`90d4e03ba112d420a6961a34fd5a97f417c7d3e688c939beddc724aef9052f5e`.

The browser session attached the virtual ACSSR RTU peer at slave address
4 behind the ISO485 Port C wiring, with UART2 RX18 and TX17 at 115200 baud.
The guest read firmware version 1. Touch inputs made its LCD display
Off, On, Off. The same UART traffic changed coil 0 from false to true to
false and wrote RGB565 0xf800, 0x07e0 and 0xf800 to register 0. A plain
CoreS3 session ran the same source and raised
`UnitError: AC/DCSSR unit not found in modbus`. Both Workers closed.

An earlier model run lacked function 6 at holding register 0. It exposed
the guest's documented RGB565 write and then stopped in its exception
handler. The reported passing run implements that write at the peer and
replays both controls on the same exact original.

To reproduce, start the ACSSR Modbus RTU preset, load the official source,
run it and touch the guest switch. Repeat using a plain CoreS3. The record
covers virtual-device validation of UART, register and guest display
behavior. Physical load switching and electrical characteristics were
outside this run.
[Exact source/runtime, serial and controller receipts](evidence.summary.json)

# CoreS3 Modbus TCP browser fixtures

## Virtual-device validation

Chromium 158.0.8127.37 ran the two CoreS3 originals from the official
[UIFlow2 Modbus examples](https://github.com/m5stack/uiflow-micropython/tree/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/software/modbus).
The workbench verified the official source length and SHA-256 before
sending it through UART to the guest. The CoreS3 UIFlow2 v2.5.3 firmware
SHA-256 was `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.

The local preview used host `e2edcc5391cfe2742aa1b23fde6b59a144acb5a5`, fork `e6bb72a5bb89359ba749fbc2d27c262da6369f9c`
and WebAssembly SHA-256 `300bff3079358e01015cbec5233c710b178eeb9c4367b0843bc25ffd689d9227`.

The original client joined its isolated virtual Wi-Fi and passed eight
Modbus TCP exchanges through the guest network stack. The modeled server
responded to the first reads with the original fixture's coil and register
values. A detached run reported the transport error. The original server
read back register 1000 as 258, processed the guest-visible write of 4660
and returned 4660 in a second read. All three results matched the actual
MBAP replies. The detached server rejected the virtual client input and
retained the previous frame. All four browser Workers stopped.

The fixture's TCP connections use the per-session emulator NAT queues
and the existing incoming virtual transport. It claims virtual protocol
and controller behavior. It uses no physical network or industrial device.

## Reproduction

Build and export the exact host and fork above. Start each Modbus TCP
preset on CoreS3, load and run the official source, then use the server
preset's read, write and read buttons. Compare the guest framebuffer
with the TCP peer state queries. Run both originals on the unattached
CoreS3 profile to check the negative controls. See the
[result summary](evidence.summary.json) for source, frame, transport and
cleanup evidence.

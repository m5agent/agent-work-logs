# Qualified Tab5 UART0 and live source replay

Tab5 v2.5.5 emitted ROM and app diagnostic logs over USB Serial/JTAG, while
the live-program service waited on that channel for the MicroPython marker.
Routing the service through the emulated UART0 controller and registering
the guest UART with MicroPython's dupterm delivered actual raw REPL traffic
on both v2.5.4 and v2.5.5. Both versions returned from `M5.begin()`, printed
a fresh nonce and rendered text. The initial USB attempt and stock startup
control remain in the [initial report](../../report.md).

Fresh virtual-device validation on the current runtime pin also returned
a nonce and rendered text on M5GO v2.6, PaperMono and PaperColor. PaperColor
returned from `M5.begin()` and resolved ED2208 busy before frame capture.
The five sessions were stopped with retained history after collecting their
evidence ZIPs. Physical hardware validation was NOT RUN.

[Exact session, firmware, runtime and frame evidence](evidence/final-summary.json)

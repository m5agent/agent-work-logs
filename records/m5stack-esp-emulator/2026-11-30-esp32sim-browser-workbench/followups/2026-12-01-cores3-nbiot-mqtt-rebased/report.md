# CoreS3 NB-IoT original MQTT examples

Host `e2ed96a18b93c891278d8eeb07b24ebbecfff6cc`, fork `82af8445b699d13cd92e22c8c36629cef198a2af`, WASM `1b675d9cb1cdfa1f9f6fb1875d134e4ba23e4fd81e7a58343b6cee52e7f490a2`,
local manifest `e16ea3c3b622b4ee571273540c7e5ecb12c40f095b86619f5fe21650cf4f559a`, and official Workbench
Flash `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.

The three unchanged CoreS3 MQTT programs subscribed to `testtopic/a` on
UIFlow2 v2.5.3. The SIM7020 Unit used UART1, the SIM7020 Module used UART2 and
the SIM7028 Unit used UART1. Each controller returned 9, 29 and 49 buffered
bytes across subscription and two publications. The guest display showed
`M5001` and `M5022` after the two Workbench inputs. Each detached original
reported `Modem not found`, and its controller rejected the message.

The SIM7028 legacy example calls `get_gprs_network_status` on a constructed
`NBIOT2Unit`. The firmware raised an `AttributeError` at that call. The
SIM7028 HTTP example places its Send button at x=251 in a 240-pixel-wide
logical portrait view. The original produced zero HTTP requests. A
landscape-only diagnostic accepted the touch, sent one POST and returned a
150-byte JSON response containing `Hello from M5Stack!`. The exact original
remains classified as a documentation defect.

These results are virtual-device validation from a local browser export.
The fixture provides an in-memory peer reached through the guest's modem
AT interface, DNS and buffered sockets. The model runs without host network
transport. It covers the serial and application data path.

To replay, build the browser runtime from the pinned fork commit and export
the matching host checkout using `bootstrap_browser_runtime.py` and
`build_public_site.py`. Select the exact CoreS3 MQTT example, start its
UIFlow2 v2.5.3 Workbench and load the pinned example. After Run and the
subscription marker, publish `M5001` then `M5022` from the Workbench and
record the guest display and controller counters. Repeat each source on the
unattached CoreS3 profile. Use `nbiot-mqtt-message` and
`unit-example-state` as documented in the fork to inspect the current
session. Interrupt the positives and stop every Worker.

[Exact inputs and results](evidence.summary.json) ·
[Legacy method call](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/nbiot2/cores3_nbiot2_example.py#L30) ·
[HTTP Send button placement](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/nbiot2/cores3_unit_nbiot2_http_example.py#L99)

The same browser runtime passed eight UART and six Power or RS232 regression
cases, including the attached originals and detached controls. The rebased fork
passed 2,088 release workspace tests, native and WASM Clippy, four sentinel
groups, CoreS3 15/15 and ADV 11/11. Tab5 recorded 25 PASS, one existing Speaker
source defect, and two cases with no original sketch. The gate booted the
hash-pinned C6 binaries without ELF symbolization. The first rebased native
run stopped after a commit metadata correction. The published source SHA above
was used for the complete gate.

Live Pages replay and physical hardware measurements were NOT RUN.

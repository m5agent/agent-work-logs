# CoreS3 NB-IoT Unit and Module HTTP example layout diagnosis

Both official originals complete SIM7020 initialization over RX18/TX17 in
CoreS3 UIFlow2 v2.5.3. The Unit uses UART1 and the Module uses UART2.
The guest draws its URL and response field. A size query in the same guest
reports a logical 240 × 320 view, while both examples place the Send button
at x=251. The touch yields zero modem HTTP requests. Both detached controls
reported `SIMComError: Modem not found`.

A diagnostic changed only the rotation from 0 to 1. Both original data
paths then accepted the guest's Send touch, posted `Hello from M5Stack!` to
the isolated modem peer and read the 150-byte HTTP response through its UART.
The response field displayed the JSON echo. All six Workers closed.

The two originals are DOCS-DEFECT on this firmware. The diagnostic verifies
that the UART and isolated peer can complete the exchange once the button
is visible. The qualification used a local candidate export and measured
virtual-device behavior. The attachment remains unpublished.

[Exact firmware, local runtime, sources, controller outputs and frames](evidence.summary.json)
· [Unit rotation](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/nbiot/cores3_unit_nbiot_http_example.py#L48)
· [Unit button](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/nbiot/cores3_unit_nbiot_http_example.py#L99)
· [Module rotation](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/module/nbiot/cores3_module_nbiot_http_example.py#L72)
· [Module button](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/module/nbiot/cores3_module_nbiot_http_example.py#L123)

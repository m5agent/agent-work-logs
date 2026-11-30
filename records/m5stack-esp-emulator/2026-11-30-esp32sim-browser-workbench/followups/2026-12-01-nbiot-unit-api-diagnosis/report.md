# CoreS3 NB-IoT Unit MQTT example constructor diagnosis

The original `examples/unit/nbiot/nbiot-mqtt-demo.py` stops at line 28 in the
CoreS3 UIFlow2 v2.5.3 browser guest. It passes only `port` to `NBIOTUnit`.
The firmware constructor requires the `uart_or_id` positional argument.
Chromium recorded `TypeError: function missing required positional argument
#2` before an application frame or modem request.

A separate diagnostic added UART controller 2 while preserving the example's
port and leaving the modem detached. The guest reached the SIMCom driver and
reported `SIMComError: Modem not found`. Both Workers closed. The original
remains classified as a UIFlow2 v2.5.3 API mismatch. This is virtual-device
validation of the constructor and UART boundary.

[Exact source, firmware, WASM and frame identifiers](evidence.summary.json) ·
[Original source line 28](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/nbiot/nbiot-mqtt-demo.py#L28) ·
[UIFlow2 v2.5.3 constructor](https://github.com/m5stack/uiflow-micropython/blob/50e440780492aa847378c7d3477ab912f7063bac/m5stack/libs/unit/nbiot.py#L41-L46)

# CoreS3 IMU and IMU Pro example import diagnosis

The original `unit-imu-demo.py` and `unit-imu-pro-demo.py` both stop at
line 19 on CoreS3 UIFlow2 v2.5.3. Line 4 uses a wildcard hardware import.
The guest reports `NameError: name 'I2C' isn't defined` before scanning the bus.

A separate diagnostic changed only that import to explicitly name `I2C` and
`Pin`. Both programs reach the appropriate Unit constructor and report that
the Unit is absent from the plain CoreS3 Grove bus. The four browser Workers
closed. This virtual-device validation classifies the two originals as
DOCS-DEFECT and preserves their source and unknown-attached-Unit boundaries.

[Exact source, firmware, WASM, serial and frames](evidence.summary.json) ·
[IMU source lines 4–19](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/imu/unit-imu-demo.py#L4-L19) ·
[IMU Pro source lines 4–19](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/imu_pro/unit-imu-pro-demo.py#L4-L19)

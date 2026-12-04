# Virtual-device validation

The guest used its stock I2C drivers through the emulated controller.
The tests uploaded the checked-in probes through the Device Service.
The service gathered session evidence before stopping the guests with purge disabled. The isolated state and build directories were removed.

| Case | Observed guest readback |
|---|---|
| Thermal2 | Median 29.5 °C, average 26.75 °C, differential 1.5 °C, refresh 6, 384 sample words |
| DoF9 | BMI270 at 0x69, magnetic field approximately (18.502, -12.252, -31.003) µT |
| DoF10 | BMI270 at 0x68, same fixture field, pressure 1002.5 hPa |
| Servos8 V2 | Angle 73°, DC voltage 11,800 mV, RGB 0x124578 |
| PaHub v2.0 and v2.1 | Same-address Joystick2 fixtures on channels 0 and 1 returned (321,654) and (777,888) |
| PaperColor, StackChan, StamPLC and StopWatch | Joystick2 (1234,2345), NCIR2 (31.25,24.5), 4Relay mode 1 and outputs (0,1,0,0) |

The first Thermal2 request supplied read-only fixture fields and received invalid_unit_input. The corrected request used differential-c=1.5 and the default read-only values. The first nonzero DoF magnetic probe expected unmapped axes. The corrected probe checked the stock default axis mapping and both IMU straps.

At the final simulator source head, workspace Clippy passed and the Port A test suite ran five passing cases, including a controller NACK for an occupied address. The guest readbacks ran on the immediately preceding behavioral revision. The later simulator change adds the collision regression test.

Physical-device and electrical validation were not run. The later legacy Unit batch is outside this record.

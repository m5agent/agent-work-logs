# StopWatch stock UIFlow2 readiness

2026-11-30. Both stock StopWatch images display their home screen on native esp32sim and the exported browser workbench. The earlier 90-second wait expected a serial marker that neither stock image emitted. The apparent duplicate boot came from merging UART0 and USB Serial/JTAG.

The regression exercises the stock home screen, Button A, and the brightness touch control on the same browser guest. The evidence records exact firmware, ROM, runtime and frame hashes. All executions used **virtual-device validation**.

[Report](report.md) · [Run record](run.json) · [Evidence](evidence/)

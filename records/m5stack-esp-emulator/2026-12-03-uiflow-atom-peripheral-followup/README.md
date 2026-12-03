# Atom peripherals under UIFlow2 v2.5.5

- Date 2026-12-03
- Result PARTIAL
- Work type code_change
- Environment esp32sim Device Service, virtual-device validation

The AtomS3 GPIO35 WS2812 path was fixed in esp32sim PR #17. The 1 kHz PWM
matrix now waits for the new duty cycle in host PR #387. M12 JPEG fixture
capture, AtomS3R LP5562 PWM, and CAM/M12 GPIO41 edges were reproduced through
the modeled data paths.

See [report](report.md), [run metadata](run.json), and [guest output](evidence/guest-summary.txt). Physical checks and unmodeled behavior were outside the execution scope.

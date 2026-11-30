# CoreS3 ENV III chart and ENV Pro temperature meter

## Virtual-device validation

Chromium 158.0.8127.37 ran the two exact M5UI originals from the official
UIFlow2 source tree `a61a29409f09f1f4bebae05e15c4bd6dcc4956b6`.
The guest was CoreS3 UIFlow2 v2.5.3 programming image
`b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.
Candidate host `2099bb389d545d7d806029f2a58d806ee12dfbd5`.
Candidate fork `d587b35c9a9fd11af908444ac0ea8e7daa90c4f2`.
Source-built WASM `80e5b764fbcb7be88a6e8e7c26ace68041bc530018ec5904bb2b8058286f6291`.

- The original ENV III chart read 242 bytes from the Port A fixture. After
  changing the input from 25.5 °C / 48.5% RH to 39 °C / 21% RH, the red trace
  moved from x=159.5 to 120.5 and the green trace from x=162.5 to 200.5 in
  the oriented 320×240 guest raster. Each trace contributed 224 pixels
  in the measured rectangle. The first oracle used the pre-rotation
  coordinates and missed both traces. The corrected oracle measures the
  rendered coordinates and verified that the two series moved in opposite
  directions. On the empty bus the original raised `OSError: 259` in the
  QMP6988 constructor.
- The original ENV Pro meter read 170 bytes from its Port A fixture. The
  LCD text changed from approximately 25.4999 to 37.50014 °C after the host
  changed the sample from 25.5 °C / 48.5% RH to 37.5 °C / 31.25% RH. The
  BME688 exposes synthetic calibration and raw ADC samples so the actual
  guest compensates them. On the empty bus the original reported
  `UnitError: ENV PRO unit maybe not connect`.

All four Workers closed on Stop. The measured values exercise device
registers and the guest display. They describe the digital model. Gas
sensing, physical environmental accuracy and electrical behavior are
outside this fixture.

## Two source dispositions

The two standalone Unit originals below failed on the same programming
image with and without the respective draft sensor fixture. Both first
raised `NameError: name 'I2C' isn't defined` before any sensor reads.
Both use `from hardware import *` at line 8 on UIFlow2 v2.5.3. The linked
M5UI originals import the names explicitly and reached their I²C
controllers on this image.

- **DOCS-DEFECT** in ENV I/II/III at the wildcard import and its failing
  constructor call. [Official source, lines 8 and 24](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/env/env_cores3.py#L8-L24)
- **DOCS-DEFECT** in standalone ENV Pro at the wildcard import and its
  failing constructor call. [Official source, lines 8 and 34](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/envpro/envpro_cores3_example.py#L8-L34)

## Reproduction

Export the matching source-built esp32sim browser runtime with LittleFS.
Start the CoreS3 ENV III chart or ENV Pro meter preset. Load the official
source and Run. Set the temperature and humidity shown above through the ENV
panel. Inspect the raw display and the controller marker
`{"t":"unit-example-state","unit":"env"}`. For the negative repeat, run the
same source on plain CoreS3 with the same programming image.

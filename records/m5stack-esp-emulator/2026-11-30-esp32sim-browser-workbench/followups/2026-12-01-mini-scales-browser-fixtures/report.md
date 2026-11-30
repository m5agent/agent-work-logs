# CoreS3 Unit Mini Scales browser examples

## Virtual-device validation

Chromium 158.0.8127.37 ran the two unmodified CoreS3 examples from the
official [UIFlow2 source tree](https://github.com/m5stack/uiflow-micropython/tree/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/miniscales)
on the UIFlow2 v2.5.3 workstation image SHA-256
`b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.
This local preview used host `c20527cb844c0acfdb1a2a6ae34d86ce2c715211`,
fork `9adda5d54428ccf052e912fd39f058bad89f8c15`, and WebAssembly SHA-256
`891a41ae4d5952ebd1008872905010a453939174a5dae9ae5bb85af66151dd76`.

| Case | Input and observations |
| --- | --- |
| Weight readout | The ADC sample changed from 100000 to 101250. The original requested an average filter of 10. Port A I²C address 0x26 returned 125 g and the guest LCD displayed 125 g. |
| Calibrate | Guest touch at the original button recorded ADC points 100000 and 102000. The guest wrote gain 20.0 and later reported `Tare: 25.0 g`. A follow-up ADC sample of 103500 yielded 175 g at the controller and the guest displayed 150 g after its tare. The controller's average setting became 5. |
| Detached controls | Both unchanged originals stopped in `unit/miniscale.py` with `MiniScale Unit not found` on the plain CoreS3 profile. |

The original UI and driver read the ADC and weight registers and wrote the
gain through the emulated CoreS3 Port A controller. The fixture uses synthetic
ADC samples and models register behavior. The underlying load cell and its
electrical accuracy are outside scope. All four Workers terminated.

## Reproduction

Build the browser runtime using the exact preview fork commit and
`platform/tools/bootstrap_browser_runtime.py --source-checkout <checkout>`.
Export the exact host, select the two Mini Scales presets and load and run
the official examples. Set the ADC field and use the guest's calibration
button in the order above. Query `unit-example-state` for `mini-scales` and
read the guest canvas. The [result summary](evidence.summary.json) records
original source hashes, guest UART, real touch coordinates, observed
controller values, framebuffer hashes and cleanup.

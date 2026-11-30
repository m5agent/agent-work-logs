# CoreS3 microphone, camera, display and time originals on Pages

Virtual-device validation on [production Pages run 46476741325](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46476741325). The Pages manifest SHA-256 before and after each replay was `e42b4f52cb348ee3f9fb4691020ee3f497b817c9347e39bd76c121cbabcdf89b`. The workbench ran the pinned official originals on CoreS3 UIFlow2 v2.5.3, composed image SHA-256 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`. Each case used Interrupt and stopped its Worker.

| Original | Result |
| --- | --- |
| Hardware Mic | PASS. The guest displayed rec…, play… and done after the I²S microphone input accepted a pinned WAV. The 48 kHz guest stream and Web Audio both counted 169,341 sample frames and 119,958 nonzero values. |
| Camera Draw | PASS. The neutral frame gained the requested red diagonal, green rectangle, yellow circle and blue text. Six inside/outside pixel samples checked the three shape positions. |
| Display canvas | PASS. The original drew its three white circles and printed `color depth: 2050`, the library's two-bit palette enum. [M5GFX enum](https://github.com/m5stack/M5GFX/blob/0.2.19/src/lgfx/v1/misc/enum.hpp#L1082-L1107) |
| Widget Screen | PASS. All 76,800 display pixels matched the quantized purple fill. |
| Widget Label | PASS. The guest displayed the final Label text. |
| Time | DOCS-DEFECT. The original renders its GMT-2 caption alongside a time eight hours behind GMT0. Guest frames show 2024-01-01 00:00 and 2023-12-31 16:00. The label is on line 24 and the second timezone call is on line 29. [Pinned original](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/system/time/cores3_time_example.py#L24-L30) |
| QR image | DOCS-DEFECT. Line 27 rotates the display to portrait while line 51 sends a 320×240 landscape image. On the original, checker→QR→checker toggled the guest's blue overlay 0→1,240→0 pixels, with a horizontally garbled camera and payload frame. On the same firmware a one-line landscape control produced a square QR outline and the readable M5-SIM-QR-255 payload. [Pinned original](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/advanced/image/cores3_image_find_qrcode_example.py#L27-L51) |

The initial canvas assertion expected plain integer 2. The replay now asserts the two-bit palette enum. The initial drawing assertion expected numerically equal grayscale channels. The final check accounts for RGB565 quantization. ALS and IMU show their startup values, with live browser input still pending.

[Original hashes, input identities, guest serial and framebuffer hashes](evidence.summary.json)

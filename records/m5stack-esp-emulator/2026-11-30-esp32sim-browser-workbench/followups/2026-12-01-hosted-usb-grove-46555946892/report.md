# CoreS3 USB Module and Grove I/O on Pages

Browser-WASM virtual-device validation replayed seven exact UIFlow2 Python originals on the production release. Each original also ran without the attachment in a fresh session. All 14 runs passed their expected outcome and closed their Worker. [Verified Pages release](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261201-1de299be)

Host `1de299be0b8bc884e987934aa7147dd4653a1137`, fork `077b318dbc2828c720c8963766430de3668f7a02`, esp32sim WASM `90c9a4c8e1cae71ce2207cc7b89291299e27604df925bc78ea3d3844c3d086de` and CoreS3 UIFlow2 v2.5.3 Flash `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`. HTTPS manifest `e3bdfd2b9c086ed2b7eb43e99391561710c68f30c33c4ec4a3a5c8290c78c8d4` matched before and after replay.

- USB Module GPIO read the virtual input masks 21 and 10 through SPI. The mouse example enumerated and observed four HID reports covering press and release, with guest cursor frame changes.
- Grove Key changed its active-low input and the guest released or pressed label. GPIO9 LED frames captured the colors emitted by the original. Grove Fader drove the ADC with 512, 2304 and 3584 and the guest displayed the distinct voltage and raw values. FlashLight emitted repeated GPIO9 pulses.
- Servo180 GPIO9 pulse widths were [1154.8, 2500.04] µs. Servo360 GPIO2 pulse widths were [1499.05, 998.55, 1499.05, 1999.54] µs. Both controller outputs held 50 Hz through the guest controls.
- Every detached session hid the corresponding controls and produced no attachment state. The receipt retains per-case source digests, frame hashes, serial and controller observations.

The first USB run selected the GPIO preset before the workbench exposed it and no Worker started. Moving the first attempt’s output while the harness was still running interrupted mouse frame capture. The replay waited for preset admission and captured both guest paths. The initial FlashLight cases timed out waiting for the full page load. The first FlashLight retry passed with the fixture but the harness queried the DOM too early in the detached case. The next detached run reached firmware loading but exceeded the 16-second Worker timeout. The final retry used the 90-second startup allowance and observed the expected outcomes for both sessions. All reruns used the same hosted release and sources.

Physical hardware measurements were NOT RUN. [Per-case receipts](evidence.summary.json)

# CoreS3 Grove, Thermal, onboard sensor and NFC Workbench examples

Seven unchanged CoreS3 originals passed in a browser export using the
pinned UIFlow2 v2.5.3 programming firmware. The fixtures exercise the
guest's ADC, LEDC, GPIO and I²C paths.

- Watering reported ADC values 16,388, 41,610 and 16,388 after the two
  input transitions. The actual guest pump output moved low, high and low.
- Grove2Grove reported 0.00, 1.27 and 0.00 and held the guest enable output
  high. Catch drove five measured 50 Hz LEDC pulse widths between 380 and
  1,070 microseconds.
- The Thermal Unit's original ran against 832 MLX90640 calibration
  EEPROM words. Each scene drew 3,625 warm pixels. The centroid moved
  from x=127 to x=202. The original driver rejected the detached bus.
- The onboard ALS original displayed 55, 650 and 55. The IMU original
  displayed the two programmed acceleration and gyro samples. Invalid
  sample controls were rejected and each final sample restored its frame.
- The NFC original read and wrote the synthetic Classic tag through the
  ST25R3916 interface. Tag removal stopped all writes. Presenting the
  same tag returned the previously written block. The detached original
  reported an I²C error.

The original CoreS3 GLASS, GLASS2, Mini OLED and OLED examples and four
detached controls passed against the same runtime. Every browser Worker
closed. The measurements describe virtual-device controller and
framebuffer behavior.

Host candidate c26a940e6781bf8bdcb9da38c8579d95bfd6d6a1 used fork d9b9e92bfc924aa2ac10ea540f516a3893fa96c8, based on the published CoreMatrix C61 milestone. The source-built WASM SHA-256 was 25f6ff561be80e494aa8c245fa38d28207708a99e75c89215577b4d3b0e7ce8e. All 20 browser sessions passed.

The same fork passed all 2,085 release workspace tests, both Clippy lanes, four sentinel groups, CoreS3 15/15 and Cardputer-ADV 11/11. Tab5 recorded 25 PASS, one speaker documentation defect caused by an extra # in the include directive, and two NOT RUN because the pinned documentation has no standalone RS485 or UIFlow2 Tab5 sketch. The first Thermal native test expected an earlier hot-spot magnitude. The corrected assertion checks that the vacated center falls to 20 °C and the new center stays at 140 °C. The browser retained the 3,625-pixel hot region in both scenes.

These are local runtime results. Hosted replay and physical hardware validation are pending.

Build the browser runtime from the pinned fork and export the matching
Workbench host. Select each original example on CoreS3, load it and Run.
Apply the workbench controls in the recorded order. For removable
attachments, repeat the same source with the fixture omitted. Observe the
guest controller state, display and UART through the case, then stop the
session.

[Exact firmware, source, runtime and guest results](evidence.summary.json)

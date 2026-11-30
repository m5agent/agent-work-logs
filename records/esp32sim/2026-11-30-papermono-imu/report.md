# PaperMono Arduino IMU replay

The path-clean image originally withheld under the archive's exact-frame check passed two native virtual-device trials. Both trials used firmware SHA-256 `1e24e9e8f8b2377b27bb959e69b6c5b67ba091c231b4b91033280eff8965a7dc`, the `m5stack-papermono` board with ROM boot, and the same simulator and mask-ROM hashes. The [capture summary](evidence/imu-summary.json) records these identities and the results for each input.

## Root cause

The historical runner selected a continuously varying IMU waveform and captured the framebuffer at fixed guest horizons. Its second capture assertion required the entire frame to match a hash from the original build. The retained original and rebuilt captures differ by 770 pixels, all within two numeric fields. Acceleration X moved from −0.30 to −0.31 g and gyroscope Z moved from 86.06 to 86.12 dps. The rebuilt motion replay read raw X = −1252 and Z = 1411 on the BMI270 at 0x68. With the guest-configured scales of 4096 LSB/g and 16.384 LSB/dps, these readings round to the rebuilt screen values. The display recorded six SSD1677 refreshes in that replay. The archive retained the original capture and hash; the original firmware bytes were unavailable, so the old build's exact sample timing and compiler-level differences were not retested.

The pinned sketch calls `M5.Imu.update()`, formats two decimal places on each axis, and pushes the sprite in landscape. Both rebuilt positive frames preserve the layout in the [Arduino docs photo](https://docs.m5stack.com/en/arduino/papermono/imu), with acceleration left and gyroscope right. The photo's readings describe a physical device in its photographed orientation. The replay uses controlled sensor values.

## Repair and replay

The runner holds one six-axis input from virtual second 3.0 and applies a second at 8.0 for the longer positive run. Separate captures at 8.0 and 14.5 seconds give the sketch time to sample and finish a panel refresh. The stationary run injects nothing. The checker checks the BMI270 register burst, reads both column headings, and decodes the X/Y/Z rows using binary glyph masks derived from the sketch's pinned M5GFX font. Only the text rows contribute to the visual verdict. Swapped valid positive frames, a stale stationary frame, an incorrect BMI270 trace and a blank framebuffer each failed as intended.

| State | Acceleration in g | Gyroscope in dps |
| --- | --- | --- |
| First | 0.12, −0.34, 0.56 | −125.00, 187.50, 250.00 |
| Second | −0.98, 0.76, −0.54 | 31.25, −62.50, 93.75 |
| Stationary | 0.00, 0.00, 1.00 | 0.00, 0.00, 0.00 |

```sh
python3 "$SIM_SRC/tools/run-paper-docs.py" papermono "$SIM" \
  "$FIRMWARE_DIR/papermono" "$OUT" --rom-dir "$ROM_DIR" \
  --source c725503807a458cb817bfe980c787e9f6b15fa3d --case imu --jobs 1
python3 "$SIM_SRC/tools/check-paper-docs.py" "$OUT"
```

Use a new output directory for each trial. Place the published merged image at `$FIRMWARE_DIR/papermono/imu/sketch.merged.bin`. The runner records the input script hashes, runtime and ROM hashes, and bitmap hashes. Both trials produced identical bitmaps for all three states. Raw logs include wall timings and machine-local output locations. Only their hashes and the parsed bus/display evidence are retained here.

The fork patch changes the PaperMono runner and checker. Reverting the patch restores the earlier test behavior. No physical or browser-WASM run was used for the PaperMono Arduino verdict.

## Publication

The [firmware archive commit](https://github.com/m5agent/m5stack-firmware-archive/commit/9803a2ebb182082470cf9bc8485822e93bfd5a8e) publishes the five case artifacts and the exact sketch. The manifest retains the historical withholding and the two passing replay receipts. The local archive and a fresh GitHub clone each passed `tools/verify.py` and `git lfs fsck` for 359 manifests and 2,686 indexed files. The fresh clone downloaded all five IMU LFS objects directly and SHA-256-verified them, then reused earlier cache objects for the whole-tree verification.

## Regression

- Workspace Cargo tests passed 2,047 with 34 filtered by the CI-style invocation. Native and WASM Clippy passed with warnings denied. Four instruction and serial sentinels matched.
- CoreS3 passed 15/15 and Cardputer-ADV passed 11/11 using the path-clean archive fixtures.
- Tab5 had 25 PASS, one original speaker DOCS-DEFECT and two NOT RUN entries without dedicated sketches. The first checker invocation lacked the retained original speaker compile receipt. Installing that receipt in the isolated fixture directory and rerunning the checker against the same captures resolved the fixture error.
- PaperDIY passed 6/6, PaperS3 passed 9/9, PaperMono had 25 PASS plus its known NFC initialization-order DOCS-DEFECT, and PaperColor had 14 PASS plus its known IR and SHT40 DOCS-DEFECT entries. Stock UIFlow2 home, input, stationary control, and USB CDC REPL checks passed on all four boards.
- LX6-A/B/C, S3-A/B/C and C6-A suites ran. Partial batch outcomes include the existing Atom stock startup and AtomS3 missing serial diagnostics, StickS3 PM1 and wakeup docs defects, and the StopWatch amplifier sequencing defect. All rerun Atom/AtomS3 exit codes matched the pinned replay. StickS3 and StopWatch reproduced the baseline docs diagnoses. NanoC6 had 16 PASS and Nesso N1 had 12 PASS plus its known power example DOCS-DEFECT. The staged C6 peer fixture recovery is included in the completed check.

# M5GFX PR #479 StopWatch virtual-device harness

ESP-IDF component project used for the three A/B/C runs (base, commit 1, PR head)
on the StopWatch virtual profile.

Files:

- `main/main.cpp`: M5GFX StopWatch harness. Rotation 0 draws a full-width
  vertical-stripe/border pattern, rotation 1 draws four transformed rectangles,
  then the firmware polls `getTouchRaw` / `getTouch` and prints `raw=...,...`
  and `mapped=...,...` markers.
- `main/CMakeLists.txt`, `sdkconfig.defaults`, `CMakeLists.txt`: ESP-IDF v6.1 build
  project (esp32s3, 16 MiB flash, OPI PSRAM 8 MiB, 80 MHz).
- `analyze_frames.py`: pure-Python PNG decoder/checker for the captured
  `evidence/frames/*.png` files.

Build:

```bash
export PATH=/opt/homebrew/opt/node@22/bin:$PATH   # only needed for host checks
. $IDF_PATH/export.sh
export M5GFX_PATH=/path/to/M5GFX/checkout         # directory name must be M5GFX
idf.py set-target esp32s3
idf.py build
python -m esptool --chip esp32s3 merge-bin -o merged.bin \
  --flash-mode dio --flash-freq 80m --flash-size 16MB \
  0x0 build/bootloader/bootloader.bin \
  0x8000 build/partition_table/partition-table.bin \
  0x10000 build/M5GFX-stopwatch-pr479.bin
```

The library sources were not modified. Builds used M5GFX commits:

- base: `96100cf6d4af2399fb9ed56b1429ef7822b6571d`
- commit 1: `4532b7e68b29cc4eb81e354fa10b11edd39c4804`
- PR head: `c54b82212dfe4ac0fd90d99d187816e9d411e426`

Virtual device run: upload the merged image to the local Device Service, create
a `stopwatch` / `esp32sim` session, capture serial markers and frames, then
inject touch points `(100,150)`, `233,348`, `(400,420)`, `(0,465)`, `(465,0)`
through the input endpoint.

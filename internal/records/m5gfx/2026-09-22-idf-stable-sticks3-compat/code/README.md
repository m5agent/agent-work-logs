# Minimal rebuildable project (M5GFX as an ESP-IDF component)

- `main/main.cpp` is the upstream M5GFX example `examples/Test/build_test/main/main.cpp`
  (m5stack/M5GFX, MIT) — it instantiates `M5GFX`/`M5Canvas` and calls `display.init()`
  (which performs StickS3 board autodetection at runtime).
- `sdkconfig.defaults` is also taken from that upstream example.
- `CMakeLists.txt` / `main/CMakeLists.txt` are the minimal project/component boilerplate.
- `.esp-build.yml` pins the IDF version and target used by the internal build dispatcher.

To rebuild: place the M5GFX source tree at `components/M5GFX`, then build the project for
`esp32s3` with the pinned IDF version.

## Minimal runtime app (second scenario)

`minimal-main.cpp` is the small app used for the second runtime scenario: it calls
`display.init()`, logs `M5GFX_INIT_OK=<bool> W=<width> H=<height>`, draws solid colour
blocks, logs `M5GFX_DRAW_DONE`, then loops at 1 Hz with `vTaskDelay` so the task watchdog
stays fed. Build it exactly like the other project (`components/M5GFX`, target `esp32s3`,
IDF v6.0.2), with `minimal-main.cpp` as `main/main.cpp`.

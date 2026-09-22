# Minimal rebuildable project (M5GFX as an ESP-IDF component)

- `main/main.cpp` is the upstream M5GFX example `examples/Test/build_test/main/main.cpp`
  (m5stack/M5GFX, MIT) — it instantiates `M5GFX`/`M5Canvas` and calls `display.init()`
  (which performs StickS3 board autodetection at runtime).
- `sdkconfig.defaults` is also taken from that upstream example.
- `CMakeLists.txt` / `main/CMakeLists.txt` are the minimal project/component boilerplate.
- `.esp-build.yml` pins the IDF version and target used by the internal build dispatcher.

To rebuild: place the M5GFX source tree at `components/M5GFX`, then build the project for
`esp32s3` with the pinned IDF version.

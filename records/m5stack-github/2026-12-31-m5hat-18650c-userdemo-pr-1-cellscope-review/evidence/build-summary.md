# Build summary

- PR head: `e26789ec6ea4b6ad55976b11a8499c60de8cd611`
- Base: `main` at `172fbb34581b81d4750ea52473d5b5e54c55be6c`
- Toolchain: ESP-IDF `v5.5.4` (PR README requirement); local rerun with ESP-IDF `v5.5.5`
  (accepted by `main/idf_component.yml`: `>=5.5.4,<6.0.0`), CMake `4.4.4`, Ninja, target `esp32s3`.
- Command: `idf.py -B <build-dir> build` in a clean checkout of the PR head.

## Clean PR head build

FAIL at configure time before compiling any source:

```text
CMake Error at main/CMakeLists.txt:1 (include):
  include could not find requested file:

    ../app/sources.cmake
```

Cause: ESP-IDF `component_get_requirements.cmake` includes each component's `CMakeLists.txt`
while the current source directory is the project root. The relative path `../app/sources.cmake`
therefore resolves one level above the repository instead of `<repo>/app/sources.cmake`, which exists.
The same `component_get_requirements.cmake` in ESP-IDF `v5.5.4` is byte-identical to the local
`v5.5.5` copy, so this is not specific to the newer patch release.

## Build with only the include path fixed

Changing line 1 to `include(${CMAKE_CURRENT_LIST_DIR}/../app/sources.cmake)` (no source changes)
completes `idf.py build` successfully:

- `CellScope.bin`: 949,488 bytes (`0xe7cf0`), app partition 0x300000, 70% free.
- `project_version`: `V1.0.0`.

## Prebuilt merged image

- File: `firmware/Hat-18650C-V1.1_StickS3_CellScope_M5UserDemo_V1.0.bin`
- Size: 1,012,800 bytes
- SHA-256: `9bfb6d4621bdd29dd2d5f6d4da2c35351e13fc9803e3a6d1770b71dd0351fca3`
  (matches `firmware/SHA256SUMS`)
- Header: ESP32-S3 image entry `0x403c8920`, SPI mode DIO, flash size 8 MB; partition table at
  0x8000 contains `nvs`, `phy_init`, `factory` @ 0x10000, `history` @ 0x310000.

## CI status at review time

- `Formatting Check`: success.
- `ESP-IDF Build Check` (`firmware` job): failure before compilation because the self-hosted runner
  could not pull `espressif/idf:v5.5.4` (`registry-1.docker.io` timeout, exit 125). That failure is
  infrastructure, not the PR build result, so the include failure above was reproduced locally.

# Build summary

- PR head: `3efbc5d86b3cce70bc0eb76eb92900aee8a1c1c9`
- Base: `b814b0358214c6be7760acc6141dfdd9efd7657c`
- Toolchain: ESP-IDF `v5.5.5` on macOS host
- Command: `idf.py set-target esp32s3 && idf.py build`
- Result: exit 0, `paper_color.bin binary size 0x3a15f0 bytes`, 63% free in `0x9f0000` app partition

## Artifacts

| Artifact | Size (bytes) | SHA-256 |
| --- | ---: | --- |
| `bootloader.bin` | 21296 | `7e8fe358fb26c3bf0a09283a43907caf047e3ab6151b35b9df9aee4b27ca73b1` |
| `paper_color.bin` | 3806704 | `cdfd183cad8fc9673de8a87a31352f810ecf1f025f47a2b1725455c2789b82e5` |
| `storage.bin` | 6291456 | not separately recorded |
| 16 MiB unmodified merged image | 16777216 | `355aa2e3f70c43bce15113085e4325c6cb11f3b9d7f8abb6e1401b35908bbcf1` |
| 16 MiB merged image with NVS fixture | 16777216 | `01cea1359040dd554df2f1d3d24f5e09db782c2a2fdae6c2c91dc487cb5a9a48` |

Offsets: bootloader `0x0`, partition table `0x8000`, app `0x10000`, FAT storage `0xa00000`.
The NVS fixture variant changes only `0x9000..0xEFFF`; app, bootloader, partition table and
storage partition bytes are identical to the unmodified image.

## Dependencies

- M5GFX submodule `0ef95eeccf50cfc4bd477419a4617abc14f049f0` (upstream tag `0.3.3`)
- M5Unified submodule `161dff312b44daf9ffc53d2522c5a26a935c63fd` (upstream tag `0.3.3`)
- `dependencies.lock`: `m5stack/m5gfx` 0.3.3, component hash
  `1b96a0450f1aff01688c7a0559154a12e142ebbab509fc7d8a2b41ff821ddb93`

## CI

`Formatting Check (./)` failed on commit `3efbc5d` (run `52894828635`), reporting only
`main/hal/storage/hal_storage.cpp`; `forward` passed.

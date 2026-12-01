# Build of m5stack/M5StopWatch-UserDemo PR #9

- Repository: https://github.com/m5stack/M5StopWatch-UserDemo
- PR head: `e7d18cfd2a66380d7374a2caae0152b94e2b7dd1` ("Update StopWatch UserDemo to V1.0")
- Base: `81099c784991dc77f522de1a5bf62ec5de9ae0b5`
- Toolchain: ESP-IDF v5.5.5 (`xtensa-esp-elf-g++ 14.2.0`, crosstool-NG esp-14.2.0_20260121), macOS arm64 host
- Dependencies fetched with `python3 ./fetch_repos.py`
  - mooncake `v2.3.3`
  - mooncake_log `v1.5.0`
  - M5GFX `0.2.19`
  - ArduinoJson `v7.4.3`
  - M5IOE1 `1.0.8` (with `patches/M5IOE1.patch`)
  - M5PM1 `1.0.6` (with `patches/M5PM1.patch`)
  - BMI270_BMM150_Sensor `0.1.2`
  - mooncake-ui `6a9caa81d7e653146f651a50481825bb29219621`, which is tag `v0.1.0`
- Managed components resolved by the component manager: `espressif/esp_codec_dev ^1.5.4`, `espressif/i2c_bus ^1.5.0`, `espressif/esp-dsp ^1.8.0`, `78/esp-wifi-connect 3.1.3`

## Command

```bash
python3 ./fetch_repos.py
idf.py -DIDF_TARGET=esp32s3 build
```

## Result

- exit status 0, 1476/1476 build steps
- Bootloader: `0x5160` bytes (`627383fcfe280df15474cade9e5bd3a8bf00cd12755eee990aeddcab01dda5b4`)
- Partition table: `f0c8b0a90126e8c580fcdca829817d1ff23cba520da1eddebc81f753120f053e`
- App image: `0x359e10` bytes = 3,514,896 bytes, `acf3675455a902c0faeab947016084b93d7397549b10feda76d7426276a7a14b`
  - smallest app partition `0x4f0000`; `0x1961f0` bytes (32%) free
- `idf.py merge-bin` merged image: 3,644,944 bytes, `f52b2629dba1c25101a8fcafe8997a5147feb37d878cbf8dcad46067fd10d95e`
- Device Service firmware import normalized it to the 16 MiB device flash: firmware SHA-256 `d854be2ea9f8a13035290491e5654ecbd2d1f5eabd28a9a48506b3f50a6cb62c`
- Compiler warnings: 17, all in pre-existing HAL/driver code (`-Wmissing-field-initializers`, two unused variables in `cst820.cpp`); none in the new UI code.

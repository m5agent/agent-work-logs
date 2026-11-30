# Source references

Reviewed PR head: `m5stack/CoreS3-UserDemo@b4f60d4` (base `1fe846a`).

## PR change

- `src/pages/AppCamera/AppCameraModel.cpp:37-53` — add `M5.In_I2C.begin()` after
  `esp_camera_deinit()` and on the `esp_camera_init()` failure path.
- `src/pages/AppCamera/AppCamera.cpp:15-25,50-56` — the page calls `CameraInit()`
  on load and `CameraDeinit()` on unload, once per visit.
- PR diff: https://github.com/m5stack/CoreS3-UserDemo/pull/5/files

## Bus ownership

- Camera SCCB pins: `src/pages/AppCamera/AppCameraModel.cpp:9-10`
  (`pin_sscb_sda = 12`, `pin_sscb_scl = 11`).
- M5GFX 0.1.17 `i2c::release()` calls `Wire1.end()` for port 1 and leaves
  SDA/SCL as GPIO input pull-ups:
  https://github.com/m5stack/M5GFX/blob/0.1.17/src/lgfx/v1/platforms/esp32/common.cpp#L1007
- M5GFX 0.1.17 `i2c::init()` re-installs `Wire1`, then saves the controller
  registers and runs a STOP:
  https://github.com/m5stack/M5GFX/blob/0.1.17/src/lgfx/v1/platforms/esp32/common.cpp#L1073
- M5GFX touch transactions are direct controller-register operations; the
  transaction path calls `i2c_set_pin` and does not require the IDF driver:
  https://github.com/m5stack/M5GFX/blob/0.1.17/src/lgfx/v1/platforms/esp32/common.cpp#L1288
- Arduino-ESP32 2.0.7 `TwoWire::begin()` returns success when the bus is already
  initialized (it logs and sets `started = true`):
  https://github.com/espressif/arduino-esp32/blob/2.0.7/libraries/Wire/src/Wire.cpp#L278

## Camera driver

- esp32-camera 2.0.4 Kconfig defaults the SCCB to I2C1:
  https://github.com/espressif/esp32-camera/blob/v2.0.4/Kconfig#L122
- `SCCB_Init()` installs the I2C driver on that port; `SCCB_Deinit()` deletes it:
  https://github.com/espressif/esp32-camera/blob/v2.0.4/driver/sccb.c#L41
- `esp_camera_init()` calls `SCCB_Init()` when `pin_sccb_sda != -1`, and the
  early `err:` path (SCCB probe or unsupported sensor) returns without calling
  `SCCB_Deinit()`:
  https://github.com/espressif/esp32-camera/blob/v2.0.4/driver/esp_camera.c#L163
  https://github.com/espressif/esp32-camera/blob/v2.0.4/driver/esp_camera.c#L250
- `esp_camera_deinit()` calls `SCCB_Deinit()`:
  https://github.com/espressif/esp32-camera/blob/v2.0.4/driver/esp_camera.c#L345
- Arduino-ESP32 2.0.7's ESP32-S3 framework defines
  `CONFIG_SCCB_HARDWARE_I2C_PORT1=1` (checked in
  `tools/sdk/esp32s3/qio_qspi/include/sdkconfig.h` of the PlatformIO package),
  so the SCCB and `M5.In_I2C` use the same controller (I2C1).

## Peripheral clock

- ESP-IDF 4.4.4 `i2c_driver_delete()` calls `i2c_hw_disable()`:
  https://github.com/espressif/esp-idf/blob/v4.4.4/components/driver/i2c.c#L408
- `i2c_hw_disable()` calls `periph_module_disable()`:
  https://github.com/espressif/esp-idf/blob/v4.4.4/components/driver/i2c.c#L213
- `i2c_driver_install()` calls `i2c_hw_enable()` /
  `periph_module_enable()`:
  https://github.com/espressif/esp-idf/blob/v4.4.4/components/driver/i2c.c#L223
  https://github.com/espressif/esp-idf/blob/v4.4.4/components/driver/i2c.c#L352

The direct-register M5GFX touch path does not call `periph_module_enable()`, so
after the SCCB driver is deleted the I2C1 clock gate stays off until
`M5.In_I2C.begin()` installs the port again.

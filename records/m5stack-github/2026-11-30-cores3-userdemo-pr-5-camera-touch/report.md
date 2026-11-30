# CoreS3-UserDemo PR #5 review report

## 1. Background

`m5stack/CoreS3-UserDemo#4` reports that after leaving the Camera page the
display keeps rendering but touch no longer responds. Issue discussion narrowed
the cause to the camera page's I2C handover: `AppCameraModel::CameraInit()` calls
`M5.In_I2C.release()` before `esp_camera_init()`, and nothing re-initializes the
internal bus when the page unloads.

PR #5 (`b4f60d4`, author GOB52) adds two calls to `M5.In_I2C.begin()`: one after
`esp_camera_deinit()` and one before returning `false` when `esp_camera_init()`
fails. The PR body reports a hardware A/B: pre-fix image not responsive after
leaving Camera, fixed image responsive. CoreS3 SE is stated as unaffected
because the camera page is only compiled for `M5CORES3`.

## 2. Change under review

`src/pages/AppCamera/AppCameraModel.cpp:37-53`:

```cpp
bool AppCameraModel::CameraInit(void) {
    M5.In_I2C.release();
    const esp_err_t err = esp_camera_init(&camera_config);
    if (err != ESP_OK) {
        Serial.printf("Camera Init Failed in AppCameraModel\r\n");
        M5.In_I2C.begin();
        return false;
    }
    return true;
}

void AppCameraModel::CameraDeinit(void) {
    esp_camera_deinit();
    M5.In_I2C.begin();
}
```

The page calls `CameraInit()` once on load and `CameraDeinit()` once on unload
(`src/pages/AppCamera/AppCamera.cpp:15-25,50-56`).

## 3. Root-cause check

The PR's description matches the library sources for this build:

1. The camera SCCB uses GPIO12/11 (`AppCameraModel.cpp:9-10`), the same pins as
   M5Unified's internal bus.
2. `M5.In_I2C.release()` is M5GFX `i2c::release(1)`. In M5GFX 0.1.17 it calls
   `Wire1.end()` and leaves SDA/SCL as GPIO input pull-ups
   (`common.cpp:1007`). This deletes the IDF I2C1 driver and disables the I2C1
   peripheral clock (`esp-idf/components/driver/i2c.c:408,461,213`).
3. Arduino-ESP32 2.0.7's ESP32-S3 `sdkconfig.h` defines
   `CONFIG_SCCB_HARDWARE_I2C_PORT1=1`; esp32-camera 2.0.4 `SCCB_Init()`
   installs its driver on I2C1 (`driver/sccb.c:41,57`), re-enabling the clock for
   the camera session.
4. `esp_camera_deinit()` calls `SCCB_Deinit()` → `i2c_driver_delete(1)`
   (`driver/esp_camera.c:345`, `driver/sccb.c:76-82`), which disables the I2C1
   clock again.
5. M5GFX's touch path is a direct controller-register transaction
   (`Touch_FT5x06::_read_data`, `beginTransaction` at `common.cpp:1288`). It
   re-routes the pins with `i2c_set_pin` but does not call
   `periph_module_enable()`, so the controller stays clock-gated. The display is
   on SPI, which explains "screen still renders, touch dead".
6. `M5.In_I2C.begin()` is M5GFX `i2c::init(1)`: it calls `Wire1.begin()`,
   installing the driver and re-enabling the clock (`common.cpp:1073`).

This is a source-level mechanism check, not a hardware measurement.

## 4. Execution

### 4.1 Build

Host: macOS. Toolchain: PlatformIO Core 6.2.0, `espressif32@6.1.0`, Arduino
2.0.7, M5GFX 0.1.17, M5Unified 0.1.17, esp32-camera resolved by
`espressif/esp32-camera@^2.0.0`, LVGL 8.3.4.

```bash
git clone https://github.com/m5stack/CoreS3-UserDemo.git
git fetch origin pull/5/head:pr5
git checkout pr5
pio run -e M5CoreS3
pio run -e M5CoreS3SE
git checkout 1fe846a
pio run -e M5CoreS3
```

Results:

| Env | Commit | Status | Flash |
| --- | --- | --- | --- |
| M5CoreS3 | `b4f60d4` | SUCCESS | 6,795,661 / 7,340,032 B (92.6%) |
| M5CoreS3SE | `b4f60d4` | SUCCESS | 6,008,153 / 7,340,032 B (81.9%) |
| M5CoreS3 | `1fe846a` | SUCCESS | 6,795,645 / 7,340,032 B (92.6%) |

The PR-head rebuild after switching back produced the same app SHA256
(`2c3cb3a5...`), so the image is reproducible with the same toolchain.

### 4.2 Virtual-device run

The local Device Service `cores3` profile models the CoreS3 display, FT6336
touch and GC0308 camera on the shared internal bus. Segmented images were
composed from the PlatformIO artifacts:

- bootloader `0x0`, partitions `0x8000`, app `0x10000`.
- PR head composed image SHA256 `39586eea...`; base `2b5dc94e...`.

Sequence: tap StartUp → HomeMenu → tap Camera → tap home → tap TOUCH. Console
output for both images:

```text
HomeMenu -> AppCamera
HomeMenu -> AppTouch
```

Frames show the camera page and the TOUCH page with the injected tap dot. The
camera page preview is black because no camera image fixture was attached; the
page itself loaded and `esp_camera_init()` did not print its failure message.

The shipped V0.5 image was run through the same sequence and also passed.

**Limit:** the pre-fix build passes, so this model does not reproduce the
hardware defect. Its I2C model completes register-level transactions without
applying the I2C1 peripheral clock gate. The runs are therefore a no-regression
check, not proof that the added `begin()` calls change behavior.

### 4.3 Failure-path source note

`esp_camera_init()` has two failure exits. The early `err:` path (SCCB probe
failure or no supported sensor) returns without freeing `s_state` or calling
`SCCB_Deinit()` (`esp_camera.c:250-252`). At that point the SCCB driver still owns
I2C1. `M5.In_I2C.begin()` then calls `Wire1.begin()`, which sees an initialized
bus, logs "Bus already started in Master Mode" and returns success without
installing M5GFX's driver (Arduino `Wire.cpp:300`). M5GFX nonetheless marks the
port initialized and runs its direct-register STOP.

Consequences:

- During the failed camera page, touch is still clocked by the SCCB driver, so
  it is not dead.
- On unload, `CameraDeinit()` calls `esp_camera_deinit()` → `SCCB_Deinit()` →
  deletes that driver, then `M5.In_I2C.begin()` releases and reinstalls the port.
  The restore on this branch is actually performed by `CameraDeinit()`.
- The new failure-path line is therefore not self-contained in the common
  early-failure case, despite the code comment. It does not regress the reported
  path, and `esp_camera_deinit()` is not safe to add there because `cam_init()`
  has not completed. This is a comment/robustness caveat, not a blocker.

## 5. Verdict

- The fix shape is correct for the reported bug: restore the internal bus after
  the camera driver releases/deletes it, and restore it on the failure path.
- No source-level defect was found in the two added calls.
- The only runtime evidence for the hardware symptom is the author's A/B; this
  review did not repeat it on hardware.
- Non-blocking caveat: the failure-path comment overstates what `begin()` does
  in the early-`err:` branch.

## 6. Limits and risks

- Physical CoreS3: `NOT RUN`.
- `esp_camera_init()` failure path: `NOT RUN` at runtime.
- CoreS3 SE runtime: `NOT RUN`; the camera page is compiled out.
- Repeated camera visits, long preview, power-cycle recovery: `NOT RUN`.
- Virtual model cannot prove the clock-gate behavior or physical I2C timing.
- Rollback: the change is two independent `begin()` calls; reverting the commit
  restores the previous behavior with no data or API migration.

## 7. Reproduction commands

```bash
# build
cd CoreS3-UserDemo
git checkout pr5
pio run -e M5CoreS3
pio run -e M5CoreS3SE

# compose (service API, artifacts uploaded from .pio/build/M5CoreS3)
# {"device_id":"cores3","kind":"segmented","segments":[
#   {"offset":"0x0","artifact_id":"<bootloader>"},
#   {"offset":"0x8000","artifact_id":"<partitions>"},
#   {"offset":"0x10000","artifact_id":"<app>"}]}
```

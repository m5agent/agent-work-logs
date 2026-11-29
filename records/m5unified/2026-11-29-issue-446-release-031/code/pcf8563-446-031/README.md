# PCF8563 0.3.1 probe (M5Dial / ESP32-S3 virtual device)

Minimal ESP-IDF application used to re-check m5stack/M5Unified#446 on the
M5Unified `0.3.1` release tag (`fb20bf98`), using the same `PCF8563_Class` driver
path on the `dial` virtual device (M5Dial / QEMU / PCF8563 register model).

It pre-arms the PCF8563 with `0x01=0x01`, `0x0F=2`, `0x0E=0x82`, then checks:

1. `0x0E` after `M5.begin(cfg)` with `cfg.disable_rtc_irq = false`
2. `0x0E` after `M5.Rtc.clearIRQ()`
3. `0x0E` after another `M5.Rtc.begin(&M5.In_I2C)`
4. `0x0E` after `M5.Rtc.setTimerIRQ(0)`
5. `0x0E` after `setTimerIRQ(3000)` + `disableIRQ()`

A second build variant (`-DPROBE_DEFAULT_ONLY=1`) covers the default
`disable_rtc_irq = true` path: it pre-arms the timer and then calls `M5.begin()`
once, to prove the default path stops it.

`M5Unified::begin()` returns immediately once the board is known
(`src/M5Unified.hpp:344-346`), so a second `M5.begin()` in the same boot does not
re-run RTC initialization. The default-true path is therefore built as a separate
image instead of being appended to the first probe.

## Build

```bash
export IDF_PATH=/path/to/esp-idf            # v6.1 used in the record
export IDF_COMPONENT_MANAGER=0
export M5GFX_PATH=/path/to/M5GFX            # 0.3.1
idf.py set-target esp32s3
idf.py build
idf.py merge-bin

# default-true variant
idf.py -B build-default -DPROBE_DEFAULT_ONLY=1 set-target esp32s3
idf.py -B build-default -DPROBE_DEFAULT_ONLY=1 build
idf.py -B build-default -DPROBE_DEFAULT_ONLY=1 merge-bin
```

`CMakeLists.txt` expects M5Unified at `../../M5Unified` relative to this project
(or adjust `_root`); M5GFX comes from `M5GFX_PATH`. Keep M5GFX as a sibling of
M5Unified: M5Unified's CMakeLists selects the component name `M5GFX` only when
`../M5GFX/CMakeLists.txt` exists.

## Run

```bash
python3 run_on_device_service.py --image build/merged-binary.bin --out run
python3 run_on_device_service.py --image build-default/merged-binary.bin --out run-default
```

Requires a reachable Device Service API (`DEVICE_SERVICE_API`, base ending in
`/api/v1`) with the `dial` profile. The completion markers are
`PCF8563_446_031_DONE` and `PCF8563_446_031_DEFAULT_DONE`.

The QEMU PCF8563 model has no countdown/TF logic, so `0x0F` does not decrement;
that is a model limit, not evidence that the timer is stopped.

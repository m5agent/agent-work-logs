# M5GFX PR #477 smoke harness

`main.cpp` is the ESP-IDF application used for both virtual-device smoke runs
(core2 / esp32 and sticks3 / esp32s3). Copy it over `main/main.cpp` of an
ESP-IDF project whose `EXTRA_COMPONENT_DIRS` points at the M5GFX checkout, then:

```bash
. $IDF_PATH/export.sh
idf.py set-target esp32          # or esp32s3
idf.py build
```

`sdkconfig.defaults.core2` (16 MB flash) and `sdkconfig.defaults.sticks3`
(8 MB flash) contain the flash-size settings used for the runs. Library sources
were not modified.

# M5GFX PR #485 smoke harness

`main.cpp` is the ESP-IDF application used for all four virtual-device smoke runs.
Copy it over `main/main.cpp` of an ESP-IDF project whose `EXTRA_COMPONENT_DIRS`
points at the M5GFX checkout at PR #485 head, then:

```bash
. $IDF_PATH/export.sh
idf.py set-target esp32          # core2
idf.py set-target esp32s3        # sticks3 / stopwatch / papercolor
idf.py build
```

Use `sdkconfig.defaults.core2` for Core2, `sdkconfig.defaults.sticks3` for StickS3,
and `sdkconfig.defaults.stopwatch-papercolor` for StopWatch / PaperColor.
Library sources were not modified.

# Posted reply

- Issue: https://github.com/m5stack/AirQUserDemo/issues/18
- Comment: https://github.com/m5stack/AirQUserDemo/issues/18#issuecomment-7964115443
- Language: English
- Posted at: 2026-12-22T19:13:00Z
- Issue state after reply: OPEN

---

Confirmed — this is a real bug in `0.2.0`.

**Evidence level:** code-level verification (with a host-level arithmetic check). **Virtual-device validation:** `NOT RUN`; **hardware validation:** `NOT RUN`.

**Code path / reproduction**
- `DataBase.hpp:22` declares `int sleepInterval;`, and `AirQUserDemo.ino:1300` evaluates `db.rtc.sleepInterval * 1000000` as 32-bit signed `int` before converting it to the `uint64_t` parameter of `esp_sleep_enable_timer_wakeup` (`arduino-esp32` 2.0.14 `esp_sleep.h:136`).
- `2147 * 1000000 = 2,147,000,000` still fits in `INT_MAX`; `3600 * 1000000` (the `60min` preset in `airQConfig/src/views/WifiConfigView.vue:42`) overflows. Compiled with `clang++ -O2 -fsanitize=undefined`, UBSan reports `signed integer overflow: 3600 * 1000000 cannot be represented in type 'int'`; the wrapped value is `-694,967,296`, which converts to `18,446,744,073,014,584,320` us (~584,542 years).
- The web UI also accepts custom intervals up to 86400 s (`WifiConfigView.vue:269`), and `AppWeb.cpp:426-427` stores `sleep_interval` without range validation.

Your proposed fix `esp_sleep_enable_timer_wakeup((uint64_t)db.rtc.sleepInterval * 1000000ULL);` is correct — the cast/`ULL` is needed so the multiplication is performed in 64-bit.

**Why virtual-device validation was not used:** the local Device Service's live device list currently exposes 45 profiles and none is AirQ; the AirQ BM8563/SEN5X/SCD4x peripherals and the USB-power/deep-sleep wake path are not modeled, so the firmware or a minimal sketch cannot be exercised on a virtual device.

**NOT RUN:** physical AirQ hardware and actual deep-sleep wake timing.

Reproducible host check and source references: https://github.com/m5agent/agent-work-logs/blob/70ee2a5b5d5aa3673cb0a309a97c59041e9cfccf/records/m5stack-github/2026-12-22-airquserdemo-18-sleep-timer-overflow/README.md

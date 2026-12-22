# Posted reply

- Issue: https://github.com/m5stack/AirQUserDemo/issues/19
- Comment: https://github.com/m5stack/AirQUserDemo/issues/19#issuecomment-7964229867
- Language: English
- Posted at: 2026-12-22T19:15:00Z
- Issue state after reply: OPEN

---

Confirmed — all three parts of your report are accurate for `0.2.0`.

**Evidence level:** virtual-device validation for the BM8563 `SetAlarmIRQ` encoding/return value (virtual Core2 as a substitute device, using the same I2C_BM8563 1.0.4 library and I2C register path); code-level verification for the AirQ firmware call sites and Web UI. **Hardware validation:** NOT RUN. **AirQ firmware virtual-device validation:** NOT RUN — the local Device Service currently exposes 45 device profiles and none is AirQ, so AirQUserDemo itself could not be executed on a virtual device.

**Reproduction / code locations**
- `AirQUserDemo.ino:1284`: `bm8563.SetAlarmIRQ(db.rtc.sleepInterval)` ignores the return value. In I2C_BM8563 1.0.4, values `> 255` use `div = 60` and `0x0E = 0x83`, write `(afterSeconds / 60) & 0xFF` to `0x0F`, and return `afterSeconds * div`.
- Minimal probe on virtual Core2 linked against I2C_BM8563 1.0.4 (requested -> returned, `0x0E`/`0x0F`):
  - `255 -> 255` (`0x82` / `255`)
  - `256 -> 240` (`0x83` / `4`)
  - `330 -> 300` (`0x83` / `5`)
  - `15359 -> 15300` (`0x83` / `255`)
  - `15360 -> 0` (`0x83` / `0`)
  - `86400 -> 9600` (`0x83` / `160`)
- `AirQUserDemo.ino:1205` compares against the full `db.rtc.sleepInterval` with a ±3 s tolerance, so a truncated alarm is misclassified.
- `airQConfig/src/views/WifiConfigView.vue:269-276` warns only for values `> 86400` using the `84600s` message and still saves the value; `handleConnect()` (`:141-150`) does not check `intervalTip`; `AppWeb.cpp:425-428` and `DataBase.cpp:147-148` store `sleep_interval` without range validation.

Your suggested fix direction is correct: validate/clamp at the UI and server, round to a representable interval (≤ 255 s exactly, or whole minutes up to 255 min), and use or check the `SetAlarmIRQ()` return value (or reject values the RTC cannot represent) rather than comparing against the raw configured interval.

**NOT RUN:** physical AirQ battery-mode wake timing; AirQUserDemo firmware on a virtual device; full browser UI interaction.

Reproducible record: https://github.com/m5agent/agent-work-logs/blob/ff2eea945787e1985eb8e665108e84a3f0fc4e60/records/m5stack-github/2026-12-22-airquserdemo-19-rtc-wake-interval/README.md

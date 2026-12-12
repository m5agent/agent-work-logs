Thanks for the precise report — reproduced on the StamPLC virtual device, and your reading of the datasheet is correct.

**Conclusion:** `WDAY` (0x13) is the only calendar register that is not BCD. It is one-hot (bit0 = Sunday … bit6 = Saturday), and the chip rotates that bit at each date carry. `src/utils/rx8130/rx8130.cpp` (v1.2.1) runs it through the same BCD codec as the other fields:

- `setTime()`, line 104: `dec2bcd(time->tm_wday)` writes `tm_wday = 5` as `0x05`, i.e. Sunday + Tuesday in one-hot;
- `getTime()`, line 125: `bcd2dec(raw & 0x7f)` turns `0x0A` into 10;
- the month/year overflow write-back, line 170, repeats `dec2bcd(time->tm_wday)`.

So the value round-trips until midnight (same wrong codec on both sides), then the carry turns `0x05` into `0x0A` — exactly the sequence you saw.

**Evidence class: virtual-device validation.** Unmodified M5StamPLC 1.2.1 `RX8130_Class`, built for the `stamplc` profile (esp32sim board `m5stack-stamplc`, ESP32-S3, 8 MiB flash, no PSRAM, internal I2C SDA 13 / SCL 15, RTC ACKs at 0x32), driven with your sequence:

```
[A after set(wday=5)]  WDAY_REG=0x05 tm_wday=5  clock=2026-01-01 23:59:50
[A after midnight]     WDAY_REG=0x0A tm_wday=10 clock=2026-01-02 00:00:00
```

Writing the datasheet one-hot value `0x20` (Friday) directly also exposes the decode side: `tm_wday` reads 20, and 40 (`0x40`) after the carry, instead of 5 and 6.

**Fix:** encode `1 << (tm_wday & 7)`, decode by bit index, and use the same encoding in the overflow write-back. With that patch the same firmware reports `0x20 -> 5` and, after midnight, `0x40 -> 6`. Patch, serial logs and build recipe: https://github.com/m5agent/agent-work-logs/blob/e5406dba2556c23a7789d0ea8b49089380635b7a/records/m5stamplc/2026-12-12-issue27-rx8130-wday/README.md

**Not covered:** there is no physical StamPLC here, so hardware validation is `NOT RUN` — VBAT/backup-domain behaviour and real-time rollover are untested, and the day carry came from the simulated RTC. Unrelated to this bug, but FYI: `M5StamPLC.cpp` does not compile against arduino-esp32 3.3.13 because `mbc_slave_set_descriptor()` / `mbc_slave_start()` now take a context pointer, so I exercised `src/utils/rx8130` byte-identically in a standalone sketch.

# Issue metadata (captured 2026-12-21 UTC)

- Repository: m5stack/M5Unified
- Issue: #473
- Title: M5Dial: バックライトが PWM のとき、内部 I2C (RTC / タッチ) がまれに NACK になる
- Author: GOB52
- Created: 2026-12-21T10:27:36Z
- State: OPEN
- Comments at capture: 0
- Language: Japanese
- Referenced versions in body:
  - M5Unified 0.3.1
  - M5GFX 0.3.1
  - PlatformIO espressif32 6.12.0 (Arduino 2.0.17)
- Body context:
  - On M5Dial, internal I2C (SDA G11 / SCL G12) occasionally NACKs the BM8563 RTC
    (0x51) and touch (0x38) address while the G9 backlight is dimmed by PWM.
  - Brightness 0, brightness 255, and LCD sleep showed 0 failures.
    Brightness 64 and 128 showed about 2.6-3.5 address NACKs/s at 400 kHz.
  - Lowering I2C to 100 kHz did not reduce failures per second.
  - Lowering PWM frequency reduced failures (44.1 kHz default: 2.7-3.6/s;
    1 kHz: 0.13/s). Tab5 backlight PWM at 44.1 kHz showed 0 failures.
  - Author notes no external pull-ups on internal I2C in the M5Dial schematic and
    links m5stack/M5Dial#17; suspects PWM switching noise on internal I2C.
  - Repro sketch counts address-only start/stop failures to 0x51 at 400 kHz with
    M5.In_I2C and M5.Display.setBrightness(128).

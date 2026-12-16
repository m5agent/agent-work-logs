# Issue thread metadata (captured 2026-12-16)

- Repository: m5stack/M5Unified
- Issue: #464
- Title: [M5StickS3] Boot loop panic (HLI Magic mismatch / LoadProhibited) when initializing WiFiProv over BLE
- Author: mlinaje
- State: OPEN
- Created: 2026-12-16T13:13:16Z
- Updated: 2026-12-16T13:13:16Z
- Comments: 0
- Language: English

Author-reported environment:
- Board: M5StickS3
- M5Stack board package: 3.3.10
- Espressif esp32 board package (working comparison): 2.0.18-arduino.5
- Arduino IDE: 2.3.11 (Windows 11)
- USB CDC On Boot: Enabled, Partition Scheme: Huge APP

Author-observed crash:
- HLI Magic mismatch: 3fc9f474, fadebead
- Guru Meditation Error: Core 1 panic'ed (LoadProhibited)
- Backtrace includes frames 0x40376813, 0x4037682d, 0x403764c5, 0x4203ee0f
- Continuous boot loop
- Disabling PSRAM and erasing flash did not resolve it under the M5StickS3 target
- Switching to ESP32S3 Dev Module on Espressif core 2.0.18 avoided the crash

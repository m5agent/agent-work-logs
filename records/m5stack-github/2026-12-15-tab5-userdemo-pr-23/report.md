# M5Tab5-UserDemo PR #23 review report

## 1. Subject

`m5stack/M5Tab5-UserDemo#23` ("feat(tab5x): add Tab5X support and bump
firmware version to V1.0", author `LuoIsHere`) adds Tab5X (ESP32-P4 revision
3.x) support beside Tab5 (revision 1.x), selects the board from the chip
revision Kconfig option, updates ESP-IDF/LVGL/ESP-Hosted components, and
changes camera, audio, Wi-Fi, display and RS485 paths.

- Head: `7166aff4d9e1565f4d4d81a2e6e3e10fd40839c6`
- Base: `fe8aa051beb9385468f7e46b909e764169df3f7a`
- Scope: 807 files, +97,167 / -64,078
- No prior review comments; read-only review, nothing pushed or changed upstream.

## 2. Build

ESP-IDF `v5.5.5` with the PR's two bundled patches built both board
configurations without errors (`build_tab5` and `build_tab5x`, 46% free in the
`0xa00000` app partition). Full settings, binary/ELF hashes and the CMake guard
test are in `evidence/build-summary.md`.

- Tab5 config: Rev v1.0 minimum, 360 MHz CPU, 200 MHz PSRAM, 64 B L2 line,
  ESP-Hosted buffers in PSRAM, `LV_DRAW_BUF_ALIGN=64`, `TAB5_BOARD_TAB5X=0`.
- Tab5X default config: Rev v3.1 minimum (`min_chip_rev_full=301`), 400 MHz
  CPU, 250 MHz PSRAM, 128 B L2 line, ESP-Hosted buffers in internal RAM,
  `LV_DRAW_BUF_ALIGN=128`, `TAB5_BOARD_TAB5X=1`.
- Binary strings confirm the variant selection: Tab5 contains
  `M5Tab5-UserDemo-WiFi` / `From M5Tab5`; Tab5X contains
  `M5Tab5X-UserDemo-WiFi` / `From M5Tab5X`.
- An invalid sdkconfig combination (PSRAM ESP-Hosted buffers with a 128 B L2
  line) stops configure with the documented `main/CMakeLists.txt:34` error.
- The two local `esp_video` host C tests (`ccm_range`, `lsc_wb`) pass.
- The PR's CI `Formatting Check` is SUCCESS on this head.

## 3. Virtual-device validation (Tab5)

Device Service `tab5` profile: esp32sim commit `3266dad3…`, board
`m5stack-tab5-auto`, ST7121/ST7123 1280x720 panel, panel-native touch, with the
matching ELF bound from the imported package. Firmware package SHA-256
`2847904f…`, normalized firmware SHA-256
`0cbea02cb491021feb09833e0de29d24e25563acc8d6abb7e6f33f4aaa5e0ba5`
(`firmware_id` same; app ELF `c5b6ac7c…`).

### Observed

| Step | Observation | Evidence |
| --- | --- | --- |
| Cold boot | Reached startup animation and launcher in ~5.5 s guest time; no panic/watchdog (`panic_count: 0`, `task_watchdog_reports: 0`); only environment noise from the virtual temperature sensor and virtual C6 (`Co-proc [0.0.0]`) | `evidence/serial-session.log`, `evidence/session-summary.json` |
| Startup version | `TAB 5` logo with `V1.0` | `evidence/frames/01-startup-v1.0.png` |
| Launcher | Tab5 board layout rendered (ST7123 panel, ILI9881C label) | `evidence/frames/02-launcher.png` |
| Touch | Raw panel tap at (589, 1144) acknowledged (`gt911`, 2 controller reports); I2C Scan window opened and scanned the internal bus (`hal init port a i2c`) | `evidence/frames/03-i2c-scan-touch.png`, serial |
| Camera | With a P6 PPM fixture, Camera opened and displayed the fixture. Serial: `SC202CS black level target 0x041 -> 0x000` and `P4 LSC white balance: R=1.6118 B=2.0227 shading=1 ...`; two consecutive frames differ | `evidence/frames/04-camera-preview.png`, `evidence/serial-camera.log` |
| Music | Music Test opened, PLAY MUSIC switched to STOP with chart output (`audio event: 2`, `state: 1`); STOP returned to IDLE (`event 0/state 0`, `event 4/state 3`) | `evidence/frames/05-music-test-playing.png`, `06-music-test-stopped.png`, `evidence/serial-music.log` |

Code locations (PR head):

- Board variant compile-time selection: `app/hal/board_variant.h` and
  `platforms/tab5/main/CMakeLists.txt:25-27`
  https://github.com/m5stack/M5Tab5-UserDemo/blob/7166aff4d9e1565f4d4d81a2e6e3e10fd40839c6/platforms/tab5/main/CMakeLists.txt#L25-L27
- Revision-driven defaults and build guards:
  `platforms/tab5/main/Kconfig.projbuild:7-32`,
  `platforms/tab5/main/CMakeLists.txt:33-43`
  https://github.com/m5stack/M5Tab5-UserDemo/blob/7166aff4d9e1565f4d4d81a2e6e3e10fd40839c6/platforms/tab5/main/Kconfig.projbuild#L7-L32
- SC202CS black-level handling on rev <3.0:
  `platforms/tab5/main/hal/components/hal_camera.cpp:578-681`
  https://github.com/m5stack/M5Tab5-UserDemo/blob/7166aff4d9e1565f4d4d81a2e6e3e10fd40839c6/platforms/tab5/main/hal/components/hal_camera.cpp#L578-L681
- Ext.Port1 power switch (Tab5X only):
  `platforms/tab5/components/m5stack_tab5/m5stack_tab5.c:417-437`
  https://github.com/m5stack/M5Tab5-UserDemo/blob/7166aff4d9e1565f4d4d81a2e6e3e10fd40839c6/platforms/tab5/components/m5stack_tab5/m5stack_tab5.c#L417-L437

## 4. Review note

The default Tab5X build inherits ESP-IDF's minimum revision **v3.1**
(`CONFIG_ESP32P4_REV_MIN_FULL=301`, app header `min_chip_rev_full=301`), while
the PR description and README describe Tab5X as ESP32-P4 revision >= 3.0. A
rev 3.0 board would reject this image at boot. Either select `Rev v3.0` in
Kconfig or document the requirement as >= v3.1; this is a non-blocking
clarification based on the built images.

## 5. Not covered

- Tab5X runtime on virtual or physical hardware: the virtual Tab5 profile is
  the rev <3.0 family; only the Tab5X build, configuration and binary
  contents were checked. Tab5X-only UI (Ext.Port1 switch, Tab5X layout) is
  NOT RUN at runtime.
- Physical Tab5/Tab5X hardware and camera color/pink-cast comparison on real
  optics: NOT RUN. The virtual camera fixture exercises the black-level write
  and LSC warning path, not optical color.
- Audio PCM output/capture: NOT RUN. `speaker_capture=true` is refused for this
  firmware SHA (`audio_unsupported`), so only UI/state transitions and serial
  audio events were observed.
- Wi-Fi access point/HTTP page and ESP-Hosted 2.12.12 C6 firmware update:
  NOT RUN. The virtual C6 companion reports `0.0.0`; no AP association or page
  load was performed.
- RS485 half-duplex direction, SD card, battery/power paths, BLE, desktop
  build, and long-run stability: NOT RUN.

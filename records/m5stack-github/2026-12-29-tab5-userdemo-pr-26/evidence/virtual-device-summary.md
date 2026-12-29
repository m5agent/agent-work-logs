# Virtual-device validation summary

- Device profile: `tab5` (esp32sim, board `m5stack-tab5-auto`, ST7121/ST7123 1280x720
  panel, panel-native touch).
- Observed runtime identity from the session: esp32sim commit `34bbe61f3d6f…`, binary
  SHA-256 `7553b69bd6f0…`.
- Imported firmware: `462f8aeff2d777c94f26304cc89cd6411ae481f45b22c8347acaadf7c057518d`
  (segmented bootloader / partition table / app from the PR head Tab5 build).
- Session ID: `d5fe10afdd9f406a8791eb209343ec49`.
- Timeline (UTC): created 2026-12-29T01:46:50Z, reached `running`, launcher frame captured,
  stopped through the session API.

## Observations

- The session reached `running` and the captured panel frame shows the Tab5 launcher screen
  with the Tab5 board diagram. See `tab5-launcher-panel.png`.
- Console log (`tab5-serial-excerpt.txt`, 1952 bytes) shows ROM boot, IDF application load,
  `ledc` / `i2s_common` init warnings, `rtc bat init`, and only the repeated virtual
  temperature-sensor range error. No panic, abort, or watchdog output.
- Crash diagnostics (`tab5-crash-summary.json`): `status=no_evidence`, `panic_count=0`,
  `task_watchdog_reports=0`, reset reason `POWERON`.
- A first attempt used a serial marker wait (`launcher-view init`); the current MooncakeUI
  build did not print that marker and timed out. The firmware still booted and rendered the
  launcher, so validation used the `running` state plus frame capture instead.

## Evidence limits

- This exercises only the rev <3.0 Tab5 branch; Tab5X runtime is NOT RUN.
- The frame endpoint returned the 720x1280 panel-native image; the display-oriented variant
  was unavailable (`frame_orientation_unavailable`) in this runtime. This is a simulator
  capture orientation note, not a finding about this PR's build-configuration change.
- Physical hardware flashing, display, touch, audio, camera, USB and network paths are
  NOT RUN.

# Tab5 automatic controller selection and Fire v2.6 candidate

Virtual-device validation used isolated Device Service sessions and binaries built with the pinned service control patch. Each session downloaded an evidence ZIP before a stop with purge disabled.

On Tab5, the first supported I2C touch address selects a stable board revision for the session. Monster and Maker Fighter selected ST7123 and the official UserDemo selected GT911. Each produced a nonuniform frame, reported zero resets, and acknowledged both reports from a tap at (360,640). Explicit fixed revisions are still available. Scan order can determine the automatic choice when firmware supports both. Monster still reports an I2C invalid-state message and ST7121 remains outside this change.

- [esp32sim runtime PR](https://github.com/m5agent/esp32sim/pull/5)
- [Device Service PR](https://github.com/m5agent/m5stack-esp-emulator/pull/368)

The Fire v2.6 candidate adds the Core-family display and buttons, 8 MiB PSRAM, MPU6886 on the board I2C bus, and a ten-pixel GPIO15 LED bar. Fire Kids Clock 1.1.0 matched the historical source SHA-256 and booted to a frame. Official UIFlow2 Fire v2.5.5 also booted to a frame. Both accepted Button A and a subsequent captured frame differed. The clock can redraw independently of input, so this difference alone does not establish a particular application action. The earlier unpatched candidate rejected the service button command. No physical, microphone, power-key, IMU injection, or LED data-plane result is claimed here.

M5GO v2.6 remains a source candidate pending a qualified device-local image. The previous Cardputer FeiyuOS reset and PaperDIY TRMNL no-frame investigation remain open.

[Fire v2.6 hardware specification](https://docs.m5stack.com/en/core/Fire_v2.6) · [Tab5 hardware revisions](https://docs.m5stack.com/en/core/Tab5)

## Tab5 deployed follow-up

Both Tab5 pull requests merged. The native service cutover verified zero active sessions before and after worker drain, preserved the previous launcher, and read back the new board profile. The deployed Monster session repeated ST7123 frame and touch readback with zero resets. The pending list had no affected historical Tab5 versions. [Deployment evidence](tab5-deploy.json)

## Fire deployed follow-up

Both Fire pull requests merged. The native service cutover verified no active sessions, preserved the previous launcher, and read back the new Fire profile. The deployed Fire Kids Clock session used the historical source image, produced a nonuniform frame and accepted Button A with zero resets. The reviewer mapping was installed after an idle-state backup. The affected historical Fire version was absent from the pending list. [Deployment evidence](fire-deploy.json)

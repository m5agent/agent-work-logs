# M5StopWatch-UserDemo PR #9 review report

## 1. Subject

`m5stack/M5StopWatch-UserDemo#9` ("Update StopWatch UserDemo to V1.0", author
`Forairaaaaa`) ports the demo UI to MCUI and pins Mooncake UI v0.1.0, while
preserving FluidBox, watch-face rotation, Wi-Fi settings and PMIC LED control.
It also adds runtime CST820/CST9217 detection, a C152-V11 multitouch test and
places FluidBox last in the launcher.

- Head: `e7d18cfd2a66380d7374a2caae0152b94e2b7dd1`
- Base: `81099c784991dc77f522de1a5bf62ec5de9ae0b5`
- Scope: 237 files, +17,912 / -97,730

The PR has no prior review comments. This is a read-only review: nothing was
pushed or changed in the upstream repository.

## 2. Build

`python3 ./fetch_repos.py` fetched all nine local components. `repos.json`
pins `mooncake-ui` at `6a9caa81d7e653146f651a50481825bb29219621`, which is
exactly tag `v0.1.0`, so the "pin Mooncake UI v0.1.0" claim is accurate.

ESP-IDF v5.5.5 (the README's stated toolchain) with `xtensa-esp-elf-g++ 14.2.0`
built the project at the PR head without errors:

```bash
python3 ./fetch_repos.py
idf.py -DIDF_TARGET=esp32s3 build
```

The app image is 3,514,896 bytes in the 5,177,344-byte `ota_0` partition (32%
free), so the MCUI port does not create a partition-size problem. The merged
16 MiB-normalized image was imported into the local Device Service as firmware
`d854be2ea9f8a13035290491e5654ecbd2d1f5eabd28a9a48506b3f50a6cb62c`. Details
and artifact hashes are in `evidence/build-pr9.md`.

The PR's own SDL simulator also builds, after the documented
`simu/fetch_repos.py` applies `simu/patches/mooncake_log-fmt-consteval.patch`.
That is a host-level check only and is not counted as device evidence.

## 3. Virtual-device session

The local Device Service exposes a `stopwatch` profile (esp32sim,
`CO5300` 466x466 round panel, CST820 touch model, 16 MiB flash, 8 MiB PSRAM).
Session `a7a2eef9e42141948466ede29ebed2e8`, runtime commit
`3d84a44a70543157ef7cdcff8963b2d3df3b2a96`, board `stopwatch`.

`evidence/crash-summary.json` records `panic_count: 0`,
`task_watchdog_reports: 0`, `core_dump.status: not_observed` and a normal
POWERON reset. The only error-class serial lines are two duplicated
`i2c.master: this port has not been initialized` messages at 354 ms emitted by
the `i2c_bus` component during its own bus initialization, immediately followed
by `i2c0 bus inited`; they are initialization noise, not a runtime fault.

### Observations

| Step | Observation | Evidence |
| --- | --- | --- |
| Cold boot | CST820 detected (chip id 0xb7, soft ver 0x02), boot logo presented in 7 ms | `evidence/serial-markers.txt`, `evidence/frames/01-first-run-guide.png` |
| First-run guide | "Long press A & B buttons to return home" page renders; holding GPIO2/GPIO1 for ~1.2 s dismisses it | `evidence/frames/01-first-run-guide.png`, serial `opening app` events |
| Launcher order | Pages are AlarmClock, WatchFace, Stopwatch, Badge, IMU, Audio.FFT, LuckyWheel, Settings, FluidBox; FluidBox is the 9th/last page | `evidence/frames/02-launcher-pages-montage.png`, `evidence/frames/03-launcher-fluidbox-last.png` |
| Home chord | A+B hold from inside Settings returns to the launcher | frame sequence in session log |
| Settings | Device group (Brightness, Volume, Button, Wi-Fi), Time & Date, Firmware "Version: V1.0" | `evidence/frames/04-settings-device-menu.png`, `evidence/frames/05-settings-firmware-version.png` |
| Diagnostics gating | No Diagnostics group on the CST820 model, consistent with `supportsMultiTouch()` returning true only for CST9217 | `evidence/frames/05-settings-firmware-version.png` |
| Wi-Fi page | Opens with an Enable Wi-Fi toggle and "Off" status | `evidence/frames/06-wifi-settings.png` |
| Stopwatch app | START changes to STOP; elapsed reads `00:00:04.11` and keeps counting | `evidence/frames/07-stopwatch-running.png` |
| Watch face | Classic face renders; an injected IMU sample rotates the composed face | `evidence/frames/08-watchface.png`, `evidence/frames/09-watchface-rotated-imu.png` |
| FluidBox | Opens from the last launcher page; two frames 2 s apart differ, so the simulation animates | `evidence/frames/10-fluidbox-frame-a.png`, `evidence/frames/11-fluidbox-frame-b.png` |
| PMIC LED path | `setPowerLed(false)` runs at display init; serial shows `M5PM1_LED: LED Enable Level: Low` | `evidence/serial-markers.txt` |

Input was delivered through the Device Service's native `button` (`a`, `b`),
`touch`, `drag` and `imu` kinds; panel coordinates are native 466x466.

Code locations matching the claims:

- App install order, FluidBox last:
  `main/main.cpp#L29-L39`
  https://github.com/m5stack/M5StopWatch-UserDemo/blob/e7d18cfd2a66380d7374a2caae0152b94e2b7dd1/main/main.cpp#L29-L39
- CST820-first then CST9217 detection:
  `main/hal/hal_touch.cpp#L25-L48`
  https://github.com/m5stack/M5StopWatch-UserDemo/blob/e7d18cfd2a66380d7374a2caae0152b94e2b7dd1/main/hal/hal_touch.cpp#L25-L48
- `supportsMultiTouch()` only true for CST9217:
  `main/hal/hal_touch.cpp#L46-L53`
  https://github.com/m5stack/M5StopWatch-UserDemo/blob/e7d18cfd2a66380d7374a2caae0152b94e2b7dd1/main/hal/hal_touch.cpp#L46-L53
- Diagnostics gating:
  `main/apps/app_setup/view/view.cpp#L444`
  https://github.com/m5stack/M5StopWatch-UserDemo/blob/e7d18cfd2a66380d7374a2caae0152b94e2b7dd1/main/apps/app_setup/view/view.cpp#L444
- Watch-face rotation by IMU orientation:
  `main/apps/app_watch_face/view/watch_face_manager.cpp#L92-L131`
  https://github.com/m5stack/M5StopWatch-UserDemo/blob/e7d18cfd2a66380d7374a2caae0152b94e2b7dd1/main/apps/app_watch_face/view/watch_face_manager.cpp#L92-L131

## 4. CI formatting failure

The `Formatting Check (./, /(assets|hal/drivers))` job fails at this head
(run `46609580232`, job `142511040382`). The workflow pins clang-format 22.

Reproduction with clang-format 22.1.8 over the same file scope (all tracked
C/C++ files, excluding `/assets` and `/hal/drivers`) reports 70 mismatching
files out of 137. Examples are assignment-alignment changes in
`main/apps/app_launcher/app_launcher.cpp` and one-line methods that
`.clang-format` wants expanded in `main/hal/hal.h`.

The full failing-file list and the first diff hunk are in
`evidence/format-failing-files.txt` and `evidence/format-check.md`. Running
clang-format over `main/` and `simu/` would clear this check; it is the only
blocking item found.

Note: base `81099c7` had 7 own formatting mismatches among the files this PR
touches or deletes, so this is not a regression introduced elsewhere; the PR
simply does not yet satisfy the repository's existing check.

## 5. Not covered

- Physical C152 and C152-V11: no local hardware.
- CST9217 detection, the V11 multitouch test page and pinch/zoom behaviour:
  the StopWatch esp32sim model exposes only a CST820 at I2C 0x15, so the
  CST9217 path cannot be exercised virtually. The model confirms only the
  C152 branch and that Diagnostics stays hidden there.
- Acoustic output, Wi-Fi association, battery/charging, and the
  `setPowerLed(true)` branch when brightness reaches 0.
- Long-run FluidBox frame rate, memory stability and thermal behaviour.
- CI formatting is a failure, not an unverified item.

## 6. Verdict

Functionally the PR meets its stated goals on the virtual C152; the build is
reproducible on the declared IDF version and the UI paths that the PR claims to
preserve all execute. The single merge-blocking item is the failing
clang-format check. Physical C152-V11 multitouch remains unverified and should
be confirmed on hardware before claiming V11 support.

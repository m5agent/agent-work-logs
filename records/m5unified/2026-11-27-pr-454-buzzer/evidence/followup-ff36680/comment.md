Reviewed the new head `ff36680` (`ff36680957c0a4cac5614ba07e326870617f6905`, force-pushed over `9ad1c39`). No blocking defect in the reviewed scope. The four follow-ups are addressed, and my earlier timing caveat is resolved. This is not a full approval, and it is not hardware validation.

### Evidence class
`virtual-device validation` (Device Service profiles `cardputer-adv` and `core2`) + `code-level verification` + CI job results. No physical hardware.

### Follow-ups 1-4
- `test_buzzer()` is called from `setup()` and covers `tone()`/`isPlaying()`/`stop()`. Both workflows build `examples/Test/build_test` (Arduino compiles `build_test.ino`; the ESP-IDF job runs `idf.py build` in that example), and your fork's runs at `ff36680` are green, including `esp32c61 (IDF 6.1)`. So the C61 job now compiles a Buzzer caller as well.
- README bullet is present.
- Header comments are present: mic/speaker share, "does not resume after sleep/power-off", I2C for `tone()`/`stop()`/`M5.update()`, and the failed-I2C return-value note.
- The table-size comment now matches the loop, which floors at 4 points.

### Isolation and PCM at `ff36680` (Cardputer-ADV)
26/26 checks pass: invalid arguments are rejected without disturbing the tone, the Buzzer does not appear in `Speaker.isPlaying()`/`getPlayingChannels()`, a public channel survives the Buzzer start/stop, `Speaker.stop()` leaves the Buzzer alone, `Speaker.end()` stops it.

Captured PCM (mono s16le), relative amplitude:

| window | 1378 Hz (public) | 2000 Hz (Buzzer) |
| --- | --- | --- |
| public only | 948 | 31 |
| Buzzer + public | 945 | 2564 |
| after `Buzzer.stop()` | 946 | 0 |

The two tones are actually mixed, and stopping one leaves the other.

### Timing caveat: resolved as virtual-device pacing
Same-probe control on the same profile: a plain `Speaker.tone(1000, 150)` takes 652 ms warm (1181 ms for the first, cold), `Buzzer.tone(1000, 150)` 697 ms, while the guest clock is real time (guest 4465 ms vs host 4445 ms). The emulated I2S consumes ~11.0k samples per guest second instead of 48k, and that matches the measurements: 150 ms of audio -> ~657 ms (measured 656 ms), 100 ms -> ~438 ms (measured 433 ms). Your hardware numbers (156 ms first tone including the lazy start, 150 ms next, 2 ms stop) are the expected behaviour. I am retracting the PARTIAL timing note, with the limit that I did not reproduce it on hardware.

### The behaviour change (external outputs)
A/B on the Core2 profile with `internal_spk = false` + `external_speaker.module_rca = true`, same sketch, same virtual device:
- `9ad1c39`: `isEnabled() = 0`, `tone()` rejected.
- `ff36680`: `isEnabled() = 1`, finite tone starts and reaches idle, continuous tone plays and `stop()` retires in 10 ms.

So external-only configurations are attached now, and `isEnabled()` correctly follows `pin_data_out`. At source level all five external branches (Atomic SPK, Atomic Echo, HAT SPK2, HAT SPK, Module Display/RCA) set `pin_data_out` before the now-unconditional `Buzzer._speaker = &Speaker`.

### Needed
- A hardware smoke test of one external output (HAT SPK / Atomic SPK / Module Display-RCA): `isEnabled()`, a 1-2 s tone, volume, and that the internal speaker is not driven instead. Your rerun covers Basic (DAC) and CoreMatrix, neither of which exercises the `_speaker` attachment change, and the local Device Service only captures audio for Cardputer. This is the one part I cannot reproduce.
- Minor: on CoreMatrix the IOE1 PWM path always takes precedence, so a configured external Speaker is ignored there and "any output `M5.begin()` configures" is not literally true on that board. One line in the header would prevent the surprise if that is intended.
- Minor: `test_buzzer()`'s `while (M5.Buzzer.isPlaying())` is unbounded. On CoreMatrix, a failed PWM disable followed by a failed power-cut write leave `_ioe1_playing` true with the retries exhausted, so the sketch would spin. A bounded loop (or a compile-only note) would be safer.

### NOT RUN
Hardware on any board; CoreMatrix/C61 runtime (no local profile); the audio content on an external output; the other `internal_spk` branches; PC/SDL; long soak.

Correction to my earlier comment: the public tone there was not 2400 Hz. It was a 64-sample 44.1 kHz buffer with a 20-sample period, i.e. 3.2 periods, so the repeated buffer is a ~689 Hz fundamental with a ~2067 Hz harmonic. The 2 kHz Buzzer measurement was valid, but the public-tone frequency label was wrong; the table above re-measures with a clean 1378 Hz buffer.

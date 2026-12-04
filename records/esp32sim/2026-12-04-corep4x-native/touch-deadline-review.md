# Core P4X touch deadline review fixes

Native virtual-device validation at esp32sim commit `9b557cb13fceff0190783cc31b350a8cdf1167bd`,
based on fork main `20e918c22b64946c0ffaf1af660dabca40cb4793`. The firmware
archive was `f06258e8bc315d2cf33d499f5acac31eeab894b6`.

- The P4 scheduler considers GPIO 1 pulse expiry and unread move deadlines when Core P4X is attached. `cst3530_deadlines_with_both_harts_in_wfi` executed WFI on both harts, verified GPIO assertion at the 30 ms deadline, and verified a 100 µs pulse.
- PYG8 reset clears the CST3530 command, cursor, sequence and report bytes. `cst3530_reset_discards_split_report` read nine bytes of a five-contact report, asserted reset, then verified cleared bytes after reset release.
- The reverse replay uses the same input script for both captures. The 10 s capture verified Function before the right swipe at 10.1 s. The 12 s capture verified Startup.

## Replay and checks

Display, stationary IMU, touch, multi-touch, RTC, battery, factory fast swipe,
300 ms drag, 1 s drag, tap and reverse passed. Existing framebuffer captures
matched the previous validation. The new reverse intermediate capture passed
the Function toolbar and SD-card icon assertions.

Reproduce with `tools/corep4x/run.sh` and `tools/corep4x/check.py`.
The RTC and battery sketches run for 12 virtual seconds on
`--board m5stack-corep4x --boot rom`. The RTC input taps (240, 420)
from 4.0 to 4.2 s. The RTC console reports the requested timestamp and
the battery console reports 3900 mV, 75% and Not charging.

Native and wasm32 strict Clippy passed. The release workspace suite with
`--include-ignored --skip external_` reported 2187 passed, 0 failed
and 0 ignored. Checks and benchmarks ran serially under nice.

## SMP hello timing

Five alternating fork-main/head pairs and five main/main control pairs per
revision, with uptime sampled before each batch. Times are median user CPU
seconds. Both per-hart instruction counts and the console SHA-256 were
identical within each revision. Both binaries ran `--boot rom --flash-mb 2
--console uart0 --max-seconds 4 --timeout 40s --no-dump` with the
revision-specific SMP bootloader and application, the common P4 hello
partition table and the revision-specific mask ROM.

| Revision | Main | Head | Main/main | Instructions, hart 0 / hart 1 |
| --- | ---: | ---: | ---: | ---: |
| rev1 | 2.66 | 2.69 | 2.68 / 2.67 | 1,440,000,000 / 1,437,722,496 |
| rev3 | 2.67 | 2.69 | 2.65 / 2.67 | 1,440,000,000 / 1,437,648,128 |

[Input, ROM, runtime and frame hashes and paired samples](evidence/touch-deadline-review.json)

## Limits

Physical hardware and browser interaction were outside this validation.
The Ethernet initialization failure in UserDemo remains the expected outcome.

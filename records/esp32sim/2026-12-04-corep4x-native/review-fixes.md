# Core P4X review fixes

The emulator branch incorporated fork main `20e918c22b64946c0ffaf1af660dabca40cb4793` with a normal
merge commit. Verification used emulator `99a8739f5ac55b373773bcd013d11c62a7718692` and firmware
archive `f06258e8bc315d2cf33d499f5acac31eeab894b6`.

- The archive index now matches the byte counts and SHA-256 hashes of README.md
  and the Core P4X rebuild record. A fresh GitHub checkout at the pushed head
  reused cached LFS objects, completed `git lfs pull`, and passed the verifier
  for 2,739 public files and 365 case manifests. A separate fresh checkout
  verified all 35 Core P4X LFS files after an unseeded pull.
- ESP-IDF v6.1 defines RX2 source 133 at bit 5 of interrupt status word 4.
  The rev3 model samples it on guest reads for either core. A modeled DMA2D
  descriptor-error IRQ verified assertion before a map write, route removal,
  interrupt clear, and chip reset. The refresh path still activates RX2
  routing when the guest writes the map.
- Native virtual-device validation passed display, IMU, touch, multi-touch,
  RTC, battery, and factory UserDemo. The six-event left swipe from x=390 to
  x=90 at y=245 opened Function after the Ethernet error. The framebuffer
  changed and showed the Function toolbar and SD-card icon. Serial output
  matched idle. The independent review script also reproduced the idle
  framebuffer. Its trace showed repeated reports between 30–40 px steps.
  The passing script reports a 60 px initial movement, which can exceed
  LVGL’s 50 px threshold in one sample. LVGL clears its accumulated
  movement on low-velocity samples. Ethernet initialization remains partial.

Both strict Clippy targets passed. The release workspace suite passed
2,185 tests with 35 filtered out. The ROMs were checked against
the release manifest where available and the repository pins for all inputs.

Five alternating fork-main versus branch pairs and five interleaved
fork-main versus fork-main pairs ran per P4 hello workload. Each guest ran
for four virtual seconds. Instruction counts and console SHA-256 matched
within each workload. One-minute load before the batch was 8.46 on 10 CPUs. CPU times are median user seconds. Noise is the
maximum absolute main/main pair delta.

| Workload | Main | Branch | Delta | Main/main noise |
| --- | ---: | ---: | ---: | ---: |
| rev1 | 2.68 | 2.71 | +1.12% | 9.39% |
| rev3 | 2.66 | 2.72 | +2.26% | 9.26% |

[Runtime, firmware, and framebuffer hashes](evidence/review-fixes.json)
and [individual benchmark samples](evidence/review-fixes-bench.json).

**NOT RUN** Physical hardware, browser guest, external-input tests, and
archive local-only verification.

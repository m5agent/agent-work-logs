# Core P4X touch report timing

The factory UserDemo at source revision `2bd4c443` stayed on Startup after a
300 px continuous swipe over 300 ms. At 40 ms spacing, a second replay also
stayed on Startup. Both PNGs matched idle byte for byte. The emulator was
`99a8739f5ac55b373773bcd013d11c62a7718692` with temporary trace instrumentation.
The merged application image SHA-256 was
`858b1c2194a9be201731c141ce87f4887149affef36b343cbc9761fddb278970`.

## Trace and root cause

The board drove LPG1 low on each update and deasserted it on report
acknowledgement. The guest read the injected positions correctly, but a
move could be delivered once on the interrupt and again through LVGL's timer.
For example, the 300 ms trace reported x=350 at 8.240257 s, raised LPG1 at
8.241091 s, and reported x=350 again at 8.241384 s without another injection.
Both reports had one contact at y=245. The additional zero-motion sample
reset the accumulated gesture distance. In the 40 ms replay the trace also
shows repeated positions later in each interval. A short-pulse experiment
alone produced the same idle frame for both inputs.

The factory image embeds the same ELF SHA-256 as the local symbol file.
Probes show that the first falling edge calls the port interrupt callback
at 8.2000 s. The LVGL port task reads the pointer immediately, then
`lv_indev_read_timer_cb` reads it at 8.2011 s, 8.2178 s, 8.2408 s, and
8.2588 s with redundant move IRQs deferred. The build sets the timer to
20 ms. LVGL's event-mode press handler resumes the timer, and its release
handler pauses it. Its gesture code clears the sum on motion below the
minimum velocity.

[UserDemo CST3xx driver](https://github.com/m5stack/M5CoreP4X-UserDemo/blob/2bd4c443/components/m5_corep4_component/third_party_component/esp_lcd_touch_cst3xx/esp_lcd_touch_cst3xx.c#L139) ·
[M5GFX CST3530 driver](https://github.com/m5stack/M5GFX/blob/504242a08f9f0518455596316cd83e92c66aeb10/src/lgfx/v1/touch/Touch_CSTxxx.inl#L92) ·
[Hynitron CST3530 V1.0 §9.6](https://admin.osptek.com/uploads/CST_3530_V1_0_adb72690f0.pdf#page=10) ·
[Timestamped trace summary](evidence/touch-trace-summary.json)

## Emulator change

Commit `0f67704df03d0c2bcd5caa8eec766c43ae88d622` emits a short low pulse for
contact transitions. The board retains the latest coordinates and permits
the guest to poll them directly. It notifies the guest about an unconsumed
move if no reports have been read for 30 ms. The 100 µs pulse and the
30 ms interval are simulator timing choices. Starting a report snapshots
all contacts through split reads. Acknowledgement of that snapshot leaves
any newer update pending. The press-to-release path still traverses board
GPIO and I²C with the unmodified guest.

## Native virtual-device validation

The checker ran the fast swipe, 300 px over 300 ms at 10 ms spacing, and
300 px over 1 s at 15.625 ms spacing. All three reached the Function toolbar
and SD-card icon. The right swipe after the 1 s left swipe returned to a
byte-identical Startup frame. A stationary tap also left Startup unchanged.
Display, IMU, RTC, battery and both Arduino touch cases passed. Arduino
touch markers and PNG hashes matched their earlier captures exactly.

The 40 ms stepwise diagnostic remained on Startup in both the coalescing
prototype and the final build.
A held coordinate can span multiple LVGL timer reads with this sparse input
and reset the gesture sum. The firmware's expected Ethernet initialization
error remains. No physical board waveforms were measured.

The browser page sends the latest pointer sample with an 8 ms default
minimum spacing and flushes a pending move before release. The Worker passes
the JSON to the WASM input queue, and the same touch event reaches the P4
board model. This supports normal continuous pointer streams when the
application and Worker deliver movement regularly. Web timer throttling or
slow pointer streams can still cause repeats. Browser execution was not run.

Reproduce with the archive image, ROMs verified against the rollout manifest
and repository pins, and a release `esp32sim-p4` binary:

```sh
tools/corep4x/run.sh user-demo /tmp/corep4x-user-demo
tools/corep4x/check.py user-demo /tmp/corep4x-user-demo
```

## Build and performance

Strict workspace Clippy and strict release WASM Clippy with `jit-tests`
passed. The release workspace run passed 2,185 tests with 0
failures, 0 ignored and 35 filtered out. The WASM build
passed. The native Clippy invocation emitted an existing Cargo manifest
warning about the default build's unused WASM JIT dependency.

The P4 SMP hello comparison ran five alternating main/branch pairs and
five main/main controls per revision. Each guest ran for 4 emulated seconds.
Median process user seconds and the largest absolute main/main pair delta
are shown below. Both cores' guest instruction counts and the console
SHA-256 matched across every sample within each revision. The pre-benchmark
load on the shared host was 8.00 11.65 10.48.

| P4 SMP workload | Fork main (s) | Branch (s) | Change | Main/main noise |
| --- | ---: | ---: | ---: | ---: |
| rev1 | 2.62 | 2.65 | +1.15% | 0.77% |
| rev3 | 2.63 | 2.64 | +0.38% | 0.76% |

[Replay and build identities](evidence/touch-summary.json) ·
[Individual benchmark samples](evidence/touch-bench-summary.json)

**NOT RUN** Physical hardware, browser execution, Device Service and
excluded external firmware tests.

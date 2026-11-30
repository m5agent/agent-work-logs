# StopWatch visible aperture and stock readiness

On the rebased mixed export, the exact esp32sim editor firmware `5a7fb2941c2dfa7b17ca57defa5ea857191e64daeb774d05da5cd427cd45fe2a` ran MicroPython across origins. The guest drew red, reported logical 468×468 and brightness 255, and produced a 466×466 frame. The stock-derived `7300ee10e6dbb0e45af8b322d50e09176331cbf916f06ae52ff7be46f60999cc` touch probe observed press, count, release, and a changed guest frame.

The physical circle contains 170,499 visible pixels. The esp32sim red frame matched each one. The oracle masks the 46,657 invisible corner pixels on both runtimes. This corrects the earlier interpretation of the raw frame difference. The red-fill and wrong-visible-pixel controls remain enforced.

The unmodified v2.5.3 stock reference `ef5e81b6da17ba04a0356b3bde782e9f0f8f93b217701a4414a52a8d8d8532c0` timed out waiting for readiness after 90 seconds on the fork milestone browser WASM. Its UART ended after ROM entry and `E (907) i2c.master: this port has not been initialized, please initialize it first`. No application-ready marker appeared. Cleanup left zero Workers. This was sent to the parent thread for fork routing. Stock readiness keeps the board QEMU-default for this release.

The required wall-clock QEMU-WASM editor previously printed a MicroPython fatal banner after ROM boot and before the ready marker. The runner captured no crash stack. Two isolated replays each passed 65 checks including hardware reset and zero Workers after Stop. An exact-firmware single-thread `icount shift=5` candidate stayed at ROM entry without a frame or ready marker during a bounded 90-second trial. It was discarded. StopWatch remains required on the existing frozen QEMU profile.

The [machine-readable summary](stopwatch-summary.json) identifies the exact firmware, runtime and receipts. Other QEMU preferences have display, input or peripheral evidence independent of editor availability.

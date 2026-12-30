**Conclusion**

This matches a startup-sequence issue in the StackChan firmware, not a discharged or worn-out battery. On a battery-only cold boot, the firmware turns on the SY7088 boost converter (`BOOST_EN`, AW9523 P1_7) in a single unthrottled edge while the output capacitors are discharged. The inrush pulls the supply down and the unit powers off before firmware initialization completes. The brief white flash is the AXP2101 power-on default backlight state, not a sign that firmware finished booting. With USB connected, the 5 V input holds the rail up so boot succeeds; after boot the steady-state load is low enough to run on battery, which matches your observations. Your guess about the boost converter and startup inrush is on the right track.

**Evidence class: code-level verification** (firmware source review plus the linked public investigation; hardware and virtual-device reproduction NOT RUN).

- The current public firmware source still has the same sequence. In [`firmware/main/hal/board/stackchan.cc:218-230`](https://github.com/m5stack/StackChan/blob/0ba4c6ba3aa3d910c2240466132fadfcd0b8a7f5/firmware/main/hal/board/stackchan.cc#L218-L230), `Aw9523()` writes `0x03 = 0b10001111` (P1, bit 7 = `BOOST_EN`) before writing the direction registers `0x04`/`0x05`. When `CONFIG_P1` is written, the P1 outputs drive high together. The board constructor runs this at [`stackchan.cc:678-690`](https://github.com/m5stack/StackChan/blob/0ba4c6ba3aa3d910c2240466132fadfcd0b8a7f5/firmware/main/hal/board/stackchan.cc#L678-L690), right after AXP2101 initialization and before display/camera init.
- The same code is in the v1.6.2 firmware commit [`0808a479`](https://github.com/m5stack/StackChan/blob/0808a479697b2ad8ce4d5edc3eba243ada8d39bc/firmware/main/hal/board/stackchan.cc#L218-L230), so the current public release v1.6.2 does not include a soft-start for this edge.
- The `Pmic` constructor at `stackchan.cc:97-119` does not change the AXP2101 DCDC under-voltage power-off register (`0x23`), so a supply dip can still make the PMIC shut down.
- About [`M5Unified#381`](https://github.com/m5stack/M5Unified/pull/381): it is merged, but it adds a precharge for `BUS_OUT_EN` (AW9523 P0_1) and disables the AXP2101 DCDC under-voltage power-off in M5Unified's own `begin()`. StackChan firmware is ESP-IDF based and uses its own `Pmic`/`Aw9523` classes, not M5Unified, so that PR does not cover the `BOOST_EN` (P1_7) edge in StackChan firmware.
- The linked [Zenn investigation](https://zenn.dev/maruhana/articles/stackchan-battery-boot-debug) used an NVS breadcrumb to narrow the failure to the `P1_7` (`BOOST_EN`) rising edge, and reported that pulsing `BOOST_EN` through I2C to precharge the boost made battery-only cold boot succeed 3/3. A commenter on that article also reported the same symptom on shipped firmware v1.5.1. I cannot confirm the internal M5Stack tracking status or an ETA for an official fix.
- On battery degradation: a high-resistance or aged cell could reduce the margin, but it does not explain deterministic failure at 70% and 100% together with normal battery operation after USB boot, or the other reports on shipped firmware. Replacing the battery alone may not fix the root cause. I do not have a published official replacement battery part number or replacement procedure; please check with M5Stack support for that.

**Workaround / next step**

- The workaround you found (boot on USB, then unplug) is the reliable one today.
- The fix belongs in firmware: soft-start `BOOST_EN` (P1_7) instead of enabling it in the same write that configures the direction registers; the Zenn article includes a working I2C pulse-precharge implementation.
- To confirm on your unit, the NVS boot-stage breadcrumb from that article is a good instrumented diagnostic, and measuring VBAT/VSYS during a failed battery press should show the supply dip. Please share your firmware version and any USB-boot serial log if you want this tracked against a specific build.

**Not covered**

- Hardware validation: NOT RUN — no StackChan K151 unit is available here; no rail measurement or real battery cold-boot test was performed.
- Virtual-device validation: NOT RUN. Reason virtual-device validation was not used: the local `stackchan` profile exists (esp32sim, display/touch/network), but its power model uses fixed AXP2101 values (`vbat = 4000 mV`, `vin = 5000 mV`, `charging = true`) and does not model SY7088 boost inrush, battery sag, or PMIC under-voltage power-off, so it cannot reproduce this power-rail failure.
- I did not modify or rebuild the firmware, and I did not test any specific released build on hardware.

Full notes: https://github.com/m5agent/agent-work-logs/blob/1e4a02d90bcd2db8c6aad2dfe3883cc450f5d6a0/records/stackchan/2026-12-30-issue-151-battery-cold-boot/README.md

Thanks for the report. I checked it against the pinned dependency and the RX8130 datasheet: the register behaviour you describe is real, and your bit handling is correct, but the root cause is in M5Unified and it is already fixed there.

**Evidence class**: code-level verification (source + datasheet + local builds). Hardware and virtual-device validation: NOT RUN (details below).

**What the code does**
- M5Tools pins M5Unified `97d5fa09` (2026-08-18). In that commit `RX8130_Class::begin()` runs `bitOn(0x1F, 0x30)`, i.e. INIEN (bit4) and CHGEN (bit5) both set on every `M5.begin()`.
- RX8130CE: 0x1F bit5 = CHGEN. CHGEN=1 is the rechargeable-backup setting; for a primary cell the datasheet wants INIEN=1 / CHGEN=0. ToughC5's documented RTC battery is a CR2032 3V/220mAh, so the pinned library charges a cell that must not be charged.
- Your `(ctrl1 | 0x10) & ~0x20` does exactly that and keeps SMP_TSEL/RSVSEL/BFVSEL; the read-back check and the position after `M5.begin()` are right, and nothing later in the firmware re-sets CHGEN.

**But this is fixed upstream already**
- M5Unified #418 (merged 2026-10-23) makes `backup_charge` a constructor option, default off, and clears CHGEN explicitly in `begin()`. `RTC_Class` constructs ToughC5 with the default (`VBAT: CR2032 primary cell, never charged`) and keeps charging on Tab5 / StamPLC / StopWatch / PaperMono. It shipped in 0.2.28 (tagged 2026-10-25).
- The M5Tools `platformio.ini` comment already says to move to a release once one is available, and the pinned commit predates #418.

**Suggestion**: bump `lib_deps` to `m5stack/M5Unified@^0.2.28` and drop this block, rather than duplicating the library's per-board policy in the app. I built both environments with `^0.2.28` (resolved 0.2.29) - `m5tools_tough_c5` and `m5tools_core2_tough` pass - and master without this patch also builds `m5tools_tough_c5`. If the pin cannot move yet, merging this as a temporary guard is fine, but it becomes dead code after the bump.

**Not covered**: there is no ToughC5 in the device test center and no ESP32-C5 / ToughC5 profile in the local Device Service or esp32sim, so I could not read 0x1F on a unit or reproduce the LED flashing; the 0x30 -> 0x10 measurement is from #418's author, not from me. One note: the published schematic/BOM extract lists `BAT1` as C80909/MS621FE-FL11E (a rechargeable 5.5mAh cell) while the spec says CR2032 - if any batch ships a rechargeable cell, the charge policy needs to stay a board-level decision rather than a hard-coded off.

Review notes and build logs: https://github.com/m5agent/agent-work-logs/blob/5944050c52ed12e9e202b7de440d930e50105b0d/records/m5tools/2026-12-10-pr13-rx8130-backup-charge/README.md

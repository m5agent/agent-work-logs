# Zenn article summary

- URL: https://zenn.dev/maruhana/articles/stackchan-battery-boot-debug
- Author: `maruhana`
- Published: `2026-08-29`; updated `2026-11-21` (per page)
- Title (JA): M5Stack CoreS3 のスタックチャンがバッテリーだけでは起動しない —— AXP2101 のレジスタ1ビットまで追い込んだ話

## Relevant findings (paraphrased)

- StackChan K151 / CoreS3 fails to boot on battery alone; screen briefly lights and turns
  off; USB boot works and unplugging USB after boot keeps it running on battery.
- Battery only boot has no USB-Serial-JTAG log, so the author added an NVS breadcrumb that
  records boot stages before failure.
- First measurement reached stage 4 (after `InitializePowerSaveTimer`, before
  `InitializeAw9523`).
- The white flash is the AXP2101 power-on default backlight state, not completed firmware
  initialization; firmware turns DLDO1 off during PMIC setup.
- After splitting `InitializeAw9523()` writes into one bit at a time with breadcrumbs, the
  second measurement stopped right before setting AW9523 P1 bit 7 high.
- Using M5Unified source mapping, `P0_1` is `BUS_OUT_EN` (already passed), while AW9523
  `P1_7` is `BOOST_EN` (SY7088 boost enable).
- Root cause: turning on the SY7088 boost converter into discharged output capacitors at
  cold boot causes inrush; the article calls this a boost startup / inrush issue.
- Fix tested by author: precharge via I2C, pulsing `BOOST_EN` (P1_7) with off-in-pulse
  delays stepping from 30000 us down to 300 us in 20 steps (~200 ms total) before
  continuous on. Result: battery-only cold boot succeeded 3 times in a row.
- Article comments: one commenter reported the same symptom on shipped firmware v1.5.1;
  another comment says M5Stack tech support replied that it would discuss with R&D and test
  further. The author did not independently test shipped firmware.

## Limits

Third-party public investigation, not our own hardware measurement. It reports the fix on
the author's modified build; no official firmware build including that fix was identified.

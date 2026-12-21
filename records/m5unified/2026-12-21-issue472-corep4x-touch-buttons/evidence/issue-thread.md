# Issue metadata (captured 2026-12-21 UTC)

- Repository: m5stack/M5Unified
- Issue: #472
- Title: CoreP4X: 画面内タッチボタン (BtnA / BtnB / BtnC) に対応してほしい
- Author: GOB52
- Created: 2026-12-21T10:08:55Z
- State: OPEN
- Comments at capture: 0
- Language: Japanese
- Referenced versions in body:
  - M5Unified develop `f1a571f`
  - M5GFX develop `d16677c`
- Body context:
  - On CoreP4X, `M5.BtnA` / `M5.BtnB` / `M5.BtnC` do not respond.
  - Author requests on-screen touch buttons like Paper / PaperS3 / Tab5 / Tab5X / StamP4XHub.
  - Author points out `board_M5CoreP4X` is missing from the on-screen touch button
    switch in `update()` and from `setTouchButtonHeightByRatio()`, and from the
    ESP32-P4 physical button switch.
  - Author proposes `tb_y = 480`, `tb_k = 409`, height `480`, and asks to confirm
    whether `getTouchPointRaw().y` increases toward the display bottom with
    touch `rotation_offset = 2`.
  - Author also notes the Tab5 comment `// (65536*3/540)` does not match value 273.

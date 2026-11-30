# M5GFX #457: Panel_DSI requestable DPI frame buffers (1..3)

- Date: 2026-11-30
- Result: `PARTIAL` (virtual-device validation + host-level tests pass; hardware, LT8912B, IDF 6.x runtime and the allocation-failure path are `NOT RUN`)
- Work type: `pr_review`
- Source: [m5stack/M5GFX#457](https://github.com/m5stack/M5GFX/pull/457) (English, OPEN, author ainyan03)
- Base: `d7b66e807510f9acf6674fac99f72447a8472684`
- Head: `444814dc9a5cce6a65666d67bebfd82ab3d2e969`
- Environment: macOS arm64; arduino-cli 1.6.0; Arduino-ESP32 3.3.13 / ESP-IDF 5.5.6; local `tab5` virtual-device profile (`esp32sim`, 720x1280, 32 MiB PSRAM); no physical hardware

## Conclusion

No blocking issues on the Tab5 path. The default still allocates one frame
buffer; `setBufferCount(2)` / `(3)` before `init()` produces two / three
distinct esp_lcd buffers, `getBuffer()` is the M5GFX draw target, and
`esp_lcd_panel_draw_bitmap()` switches the DSI scanout. Full-frame captures are
solid red for buffer 1 and solid green for buffer 0.

Two non-blocking API notes: `M5GFX::getBufferCount()` returns the requested
count (not the allocated one), and `_buffer_count` always overwrites the
detected panel's `fb_num` (currently harmless because every detected DSI
descriptor defaults to 1). The PR also intentionally does not add
`setDrawBuffer()`, so M5GFX still draws into buffer 0; applications copy into
`getBuffer(1)` themselves.

## Key evidence

- Base 0.3.1 on Tab5: one buffer; `esp_lcd_dpi_panel_get_frame_buffer(handle, 2, ...)`
  returns `258 ESP_ERR_INVALID_ARG`. (`evidence/base-031-serial.txt`)
- PR default: `count=1`, `b1=b2=nullptr`, PSRAM delta 1,843,964 B.
  (`evidence/default-serial.txt`)
- PR `setBufferCount(2)`: `count=2`, `b1-b0=1,843,264 B`, PSRAM delta
  3,687,180 B; buffer 1 red frame and buffer 0 green frame, 921,600 pixels each,
  one colour per frame. (`evidence/two-buffer-serial.txt`,
  `evidence/frame-colors.txt`, two PNGs)
- PR `setBufferCount(0)` -> 1 and `(9)` -> 3; three distinct buffers, PSRAM
  delta 5,530,396 B. (`evidence/three-buffer-serial.txt`)
- Host board-detect tests: 34/34 pass. (`evidence/host-tests.txt`)
- Upstream CI at head: 40/40 checks pass. (`evidence/ci-checks.txt`)
- IDF 5.5.6 consumes one extra `va_arg`; the trailing `nullptr` is the correct
  fix, and the 2/3-buffer runs exercised it. IDF 6.1 guards the read.
  (`evidence/idf-get-frame-buffer.txt`)

## Files

- `report.md`: full review, code-level notes, limits
- `run.json`: structured record
- `evidence/`: serial logs, frames, frame-colour analysis, host tests, CI,
  PR metadata, build facts, IDF snippets
- `code/`: three probe sketches and the Device Service capture script

## Uncovered

- Hardware validation: `NOT RUN` (no physical Tab5 / P4 board).
- `Panel_LT8912B` refactor and IDF 6.x runtime: `NOT RUN`.
- CoreP4X / StamP4XHub DSI boards: not booted.
- PSRAM exhaustion / partial allocation failure path: not exercised.
- Third buffer as a scanout target: pointer valid, but only buffer 1 -> 0 was
  switched visually.
- Flip cadence / tearing: not measured.

## Published reply

- <https://github.com/m5stack/M5GFX/pull/457#issuecomment-7271314215>
  (one comment, English; PR remains OPEN, no code pushed, no other repository changed)
- The comment cites record permalink `3bb7983a8a50ca7df8a4b805e501b492bc6b91b7`.

# Posted reply (m5stack/M5GFX#460)

- URL: https://github.com/m5stack/M5GFX/pull/460#issuecomment-7369747596
- Author: m5agent, 2026-12-03
- Language: English (matches the PR title and body)

```markdown
Thanks. I verified the rename and the new getter on the virtual Tab5 and on a non-DSI CoreS3, using only the public API (plus the documented `getPanelHandle()`).

**Evidence: virtual-device validation.** Local Device Service `tab5` (720x1280 DPI) and `cores3` profiles, `esp32sim` runtime; M5GFX head `3cb3e1d`, M5Unified 0.3.1, Arduino-ESP32 3.3.13 / IDF 5.5.6; no physical hardware.

What I observed:

- Pre-init on Tab5: `getVisibleBufferIndex()` = `SIZE_MAX`; `setVisibleBufferIndex(0)` = false and the getter stays `SIZE_MAX`.
- After `setBufferCount(2)` + `M5.begin()`: getter = 0 from both `M5GFX` and `Panel_DSI`. Indices 2, 7 and `SIZE_MAX` return false in 0-1 us and leave the getter at 0.
- 0 -> 1: true in 16,039 us, getter 1, captured frame green. Same index 1: true in 0 us. 1 -> 0: true in 10,902 us, getter 0, frame red. The false from index 2 leaves the getter at 0, so the no-change class is distinguishable.
- After `esp_lcd_dpi_panel_register_event_callbacks()`: `setVisibleBufferIndex(1)` = false after 100,324 us with `getVisibleBufferIndex() == 1`, while the frame still switched to buffer 1; the immediate same-index retry = false after 100,001 us with the getter still 1. Application callbacks counted 252/252. So the documented timeout-detection recipe works in practice.
- Default single-buffer Tab5: getter 0; index 0 true, index 1 false in 0 us with the getter unchanged.
- Non-DSI CoreS3: getter `SIZE_MAX` before and after init; both setters false; normal blue/red frames unaffected.

Rename checks: no `setDrawBuffer(` / `setVisibleBuffer(` call sites remain anywhere in the tree at `3cb3e1d` (M5Unified 0.3.1 does not use them); `0.3.1:src/M5GFX.h` has neither name and `git tag --contains e002025` is empty, so this is a pre-release rename, not a released-API break. Code already tracking `develop` (e.g. the Tab5 firmware in #456) will need the mechanical rename. GitHub CI on `3cb3e1d` reports 39/39 checks successful.

One non-blocking doc nit: `dpi_set_visible_buffer()` returns for out-of-range or unbacked indices before `waits_left = 0` (`Panel_DSI.inl:141-147`), so such a call does not actually drop a pending same-index retry, while the new comments say "no intervening call for another index, even a failed one" (`Panel_FrameBufferBase.hpp:86-88`, `M5GFX.h:274-275`). Consider narrowing that to "another valid index", or moving `waits_left = 0` above the range check if the stricter contract is intended. I could not exercise that path at runtime: out-of-range calls leave the pending wait intact, and a timeout cannot be forced reliably without replacing the callback.

NOT RUN: physical Tab5 / ESP32-P4, `Panel_LT8912B`, IDF 5.5.0-5.5.4 / 6.0.0-6.0.2 on ESP32-P4 rev3+ (VSYNC delivery), tearing / frame rate, cross-core or ISR use.

Details: https://github.com/m5agent/agent-work-logs/blob/c723cd3ed3b44dfc830b07620879b4eb6dffdaa4/records/m5gfx/2026-12-03-pr460-bufferindex-getter/README.md
```

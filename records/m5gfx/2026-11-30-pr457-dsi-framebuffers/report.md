# M5GFX #457 review: Panel_DSI requestable frame-buffer count (1..3)

- Date: 2026-11-30
- Result: `PARTIAL` (virtual-device validation and host-level tests pass; hardware, LT8912B, IDF 6.x runtime and the allocation-failure path are `NOT RUN`)
- Work type: `pr_review`
- Source: [m5stack/M5GFX#457](https://github.com/m5stack/M5GFX/pull/457), author ainyan03, English, OPEN
- Related: [m5stack/M5GFX#456](https://github.com/m5stack/M5GFX/issues/456), [lovyan03/LovyanGFX#1026](https://github.com/lovyan03/LovyanGFX/pull/1026)
- Base: `d7b66e807510f9acf6674fac99f72447a8472684` (`develop`, 0.3.1 merge)
- Head: `444814dc9a5cce6a65666d67bebfd82ab3d2e969`
- Diff: 11 files, +178 / -26

## Conclusion

No blocking issues found. The PR does what it says on the Tab5 path:

1. The default is still one DPI frame buffer. A boot without `setBufferCount()`
   reports `getBufferCount()==1`, a null buffer 1/2, and one 720x1280 RGB565
   allocation (1,843,964 B PSRAM delta).
2. `setBufferCount(2)` before `init()` produces two distinct esp_lcd buffers.
   M5GFX still draws into buffer 0, and `esp_lcd_panel_draw_bitmap()` with
   buffer 1 / buffer 0 switches the panel. The captured full frames are solid
   red (buffer 1) and solid green (buffer 0), 921,600 pixels each.
3. `setBufferCount(9)` is clamped to 3 and the three-buffer fetch path returns
   three distinct non-null pointers.
4. The host board-detect suite is 34/34, the non-P4 build still compiles, and
   all 40 upstream CI checks pass.

The API is not a complete replacement for the local `_lines_buffer` rebind
discussed in #456: M5GFX itself always draws into buffer 0. An application that
paints into an `M5Canvas` and copies the canvas into `getBuffer(1)` is covered;
an application that wants M5GFX's own drawing to target the back buffer still
has to do the derived-struct retarget. The PR body states this boundary
explicitly, so it is a scope question rather than a defect.

Two non-blocking API notes are listed under "Code-level findings".

## Runtime environment

- Host: macOS arm64, no physical Tab5 or other P4 hardware attached.
- Toolchain: arduino-cli 1.6.0; Arduino-ESP32 3.3.13; ESP-IDF 5.5.6
  (`esp32p4-libs` 3.3.13); FQBN `esp32:esp32:m5stack_tab5`.
- Library input: PR head copied to `./libs/M5GFX`; the compiled dependency file
  resolves `M5GFX.cpp` and `Panel_DSI.inl` from that copy, not from the core
  bundle.
- Virtual device: local Device Service `tab5` profile, `esp32sim` runtime,
  board `m5stack-tab5`, 16 MiB flash / 32 MiB PSRAM, 720x1280 DSI frame capture.
  Runtime identity:
  - commit `4cbb3e94091442386cea09aa2f1287725c1b995e`
  - binary SHA256 `5010d7a39ba25306fbea7443ced7a0dfa73f968584bc84d93d30fadf0cfefc1f`
  - ROM SHA256 `948f2c7d108d04a9c3a982f9c1c498fb17f2c4a68abc51f87782592034d7ce44`
- Base firmware was built from the 0.3.1 library used for #456. `diff -rq`
  against a clean d7b66e8 worktree reports no differences, so the base result is
  the PR base source.

## Execution and evidence

### Base 0.3.1 (reproduces #456)

Standalone DPI probe, not an M5GFX API test:

```
PROBE handle=... get1=0 b1=... get2=258 b2=0x0
PROBE get2_name=ESP_ERR_INVALID_ARG
```

One buffer is allocated; asking for two returns 258 (`ESP_ERR_INVALID_ARG`).
Firmware SHA256 `ed818481bd71ae4d6042486d5a8f0cd6a75bc3609d219d2dda242d6070a692d0`.
Serial: `evidence/base-031-serial.txt`.

### PR default (no `setBufferCount`)

```
DEFAULT_INIT ok=1 board=22 requested=1 free_before=33551856 free_after=31707892 delta=1843964
DEFAULT_PANEL count=1 b0=... b1=0x0 b2=0x0 handle=...
DEFAULT_DRAW first=001f
DEFAULT_DONE
```

One buffer, no second/third pointer, one 720x1280 RGB565 allocation. Firmware
SHA256 `4b70010ddedb8471c336a49595842bc1a44ea45ee10381624488b5de674bb4e4`.
Serial: `evidence/default-serial.txt`.

### PR `setBufferCount(2)`

```
INIT ok=1 board=22 requested=2 free_before=33551856 free_after=29864676 delta=3687180
PANEL native=720x1280 logical=720x1280 count=2 b0=0x48000a40 b1=0x481c2a80 b2=0x0 handle=0x4ff3e520
GET buffer=0x48000a40 equals0=1 b1_minus_b0=1843264
DRAW_B0 csum=d6736180 first=001f
SHOW_B1 handle=... b1=...
SHOW_B0 b0=... csum=38263000
PROBE_DONE
```

- `getBuffer()` equals `getBuffer(0)`, and `fillScreen(0x001F)` writes `0x001F`
  into buffer 0, so M5GFX's draw target is the advertised buffer 0.
- Buffer 1 is 1,843,264 B above buffer 0; the PSRAM delta for two buffers is
  3,687,180 B.
- Buffer 1 filled with `0xF800` and passed to `esp_lcd_panel_draw_bitmap()`
  produces a solid red 720x1280 frame (PNG SHA256
  `515463f8923de28303aebb8b26d9e385d5fcaec7003b29c83e0d1877b9e8d680`).
- M5GFX `fillScreen(0x07E0)` into buffer 0 and `draw_bitmap(..., buffer0)`
  produces a solid green frame (PNG SHA256
  `6c21664be07a8cb2c54e11aab3478dd9ee12753b26e474424c22040eb100eabd`).
- Every pixel of both frames is one colour; see `evidence/frame-colors.txt`.

Firmware SHA256 `39ce51f567b4bbaaf8c2174e76710949c078699b99fb98c7794e3a9ad73f1ae1`.
Serial: `evidence/two-buffer-serial.txt`. Frames:
`evidence/frame-buffer1-red.png`, `evidence/frame-buffer0-green.png`.

### PR clamp and three buffers

```
CLAMP low0=1 high9=3 INIT ok=1 board=22 delta=5530396
THREE_PANEL count=3 b0=... b1=... b2=...
THREE_DONE
```

`setBufferCount(0)` clamps to 1, `setBufferCount(9)` clamps to 3; three distinct
pointers are returned and the delta is 5,530,396 B (three buffers plus
allocator metadata). The third buffer was not used as a scanout target; only
buffers 1 and 0 were switched visually.

Firmware SHA256 `9ad0059e0fd3d26957f13e28300c63004828d48ae25d83ec028d8bd6b26aa992`.
Serial: `evidence/three-buffer-serial.txt`.

### Host tests and CI

- `CXX=clang++ sh test/board_detect/run.sh` -> `C++ test programs: 34 passed`,
  exit 0. Full output: `evidence/host-tests.txt`.
- Upstream CI at head: 40/40 checks pass (Arduino matrix, IDF 5.1/5.4/5.5/6.0
  builds, host, catalog, translation-unit consistency).
  `evidence/ci-checks.txt`.
- The same PR-head library compiles for `esp32:esp32:m5stack_cores3`
  (`448283 B` program, `23916 B` globals); it was a compile check only.

## Code-level findings

### The IDF 5.x trailing argument workaround is correct

IDF 5.5.6 consumes one `va_arg` after the last output pointer
(`esp_lcd_panel_dpi.c:420-423`). Passing a trailing `nullptr` makes that read
defined; the loop never writes through it. The 2- and 3-buffer probes ran on
IDF 5.5.6, so this is exercised. IDF 6.1 guards the last read
(`if (i < fb_num - 1)`), so the extra argument is harmless there too. The
1..3 clamp matches `DPI_PANEL_MAX_FB_NUM == 3` and the `fb_num <= num_fbs`
check. Details and snippets: `evidence/idf-get-frame-buffer.txt`.

### Non-blocking note 1: `M5GFX::getBufferCount()` means "requested", not "allocated"

`src/M5GFX.h:260-265` returns `_buffer_count`. The panel's
`Panel_DSI::getBufferCount()` returns the allocated count. On a non-DSI board,
`M5.Display.setBufferCount(2)` followed by `getBufferCount()` returns 2 even
though the panel exposes no such buffers. The doc comment says "requested" and
warns about casting, but the shared name is easy to misuse. Consider
`getRequestedBufferCount()`, or returning the panel count when a panel exists.

### Non-blocking note 2: `_buffer_count` always overwrites the panel descriptor's `fb_num`

`src/M5GFX.cpp:1066-1070` copies `fb_num = _buffer_count` (default 1) into the
detected panel just before `init()`. Today no detected DSI descriptor sets a
different default, so there is no behavior change. If a future board descriptor
wants 2 by default, M5GFX would overwrite it with 1 unless the app calls
`setBufferCount()`. A `0 = unset` sentinel (only write when the app requested a
count) would avoid that; a code comment documenting the override would also be
enough for now.

### Scope note: no `setDrawBuffer()`

#456 also discussed `setDrawBuffer(index)`, which would rebuild `_lines_buffer`
so M5GFX itself draws into the back buffer. This PR deliberately leaves the draw
target at buffer 0 and exposes the back buffer for the application. That covers
the canvas -> back buffer -> `draw_bitmap()` flow described in the issue, but
not direct M5GFX drawing into the back buffer. The PR body states this
explicitly; just confirming it is the intended scope.

### Test coverage note

The host shim `test/board_detect/support/dsi_devices.hpp` was renamed/adapted
so the P4 tests still compile, but no test asserts that `setBufferCount()` is
applied to the detected panel before `init()`. That ordering is the fragile part
of the change. The virtual-device run covers it end to end, but a host assertion
would protect it against future refactors.

## Not covered / limits

- `hardware validation`: `NOT RUN`. No physical Tab5, CoreP4X or StamP4XHub on
  this host.
- `Panel_LT8912B`: the getter refactor and the extra `nullptr` argument were
  not run (no LT8912B profile/board available).
- IDF 6.x runtime: `NOT RUN`; only source-level comparison with the local IDF
  6.1 tree. The executed runtime was IDF 5.5.6.
- Other detected DSI boards (CoreP4X ST7102, StamP4XHub ST7121/ST7123) were not
  booted; the `_buffer_count` path is board-agnostic but their DSI models differ.
- PSRAM exhaustion / partial allocation failure: `NOT RUN`. The `init()` false
  return and any cleanup on that path were not exercised.
- Third buffer as a scanout target: the pointer is valid and distinct, but only
  buffer 1 -> buffer 0 switching was captured.
- Flip cadence and tearing: not measured; this review only proves the scanout
  follows the buffer passed to `draw_bitmap()`.

## Rollback

No source change was made by this review. If the PR is merged and later needs a
rollback, reverting the merge commit restores the 0.3.1 one-buffer behavior;
`fb_num` defaults to 1, so reverting affects only applications that opted in.

## Files

- `README.md`: quick summary and index
- `report.md`: this report
- `run.json`: structured record
- `evidence/`: serial logs, frames, frame-colour analysis, host tests, CI
  checks, PR metadata, build facts, IDF snippets
- `code/`: the three probe sketches and the Device Service capture script

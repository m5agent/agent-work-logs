# M5GFX #425 follow-up: 0.3.1 builds for esp32 on ESP-IDF 6.1.1

- Date: `2026-11-29`
- Result: `PASS` (code-level verification: build + source)
- Work type: `issue`
- Source: [m5stack/M5GFX#425](https://github.com/m5stack/M5GFX/issues/425), maintainer `ainyan03`
  comment 2026-11-29T04:03:56Z: "an update containing the fix for this issue (#429) has just been
  released as M5GFX 0.3.1. Please update and check that it builds with ESP-IDF 6.1.1."
- Release under test: M5GFX `0.3.1` = `504242a08f9f0518455596316cd83e92c66aeb10` (lightweight tag on
  `master`)
- Fix under test: PR [#429](https://github.com/m5stack/M5GFX/pull/429) head
  `2328ff8605f6cd25a32615122ee139927b64b28a`, merged as `179a5c98`
- Environment: macOS arm64, native ESP-IDF `v6.1.1` (`051e4c4e`) from `~/Documents/esp-idf-6.1`,
  `xtensa-esp-elf-g++ 15.2.0`; minimal ESP-IDF app with M5GFX as a component, target `esp32`

## Conclusion

- The `Panel_CVBS.inl` shipped in `0.3.1` is byte-identical to the PR #429 head that was reviewed
  here (SHA-256 `5665d379…a7ff5`), so what shipped is the reviewed change, not a variant of it.
- `0.3.0` (`28d4794`) still fails on ESP-IDF 6.1.1 with the same five `dac_ll_*` errors as reported.
- `0.3.1` builds the whole library for `esp32` on ESP-IDF 6.1.1: 1057 steps, `Project build complete`,
  `m5gfx425.bin` 312,368 bytes, SHA-256 `b77ba2a2…8073e`.
- The release CI is green on the tag, and its `esp32` jobs at IDF 5.1.6 / 5.4.3 / 6.0.2 pass, so the
  old-call branch is still exercised for older SDKs.
- There is still no `esp32` + 6.1.x job in `IDFBuild.yml`; the 6.1.1 path is covered only by this
  local build, not by upstream CI.

## Key evidence

- Tag: `refs/tags/0.3.1` = `504242a08f9f0518455596316cd83e92c66aeb10`; `library.properties`
  `version=0.3.1`, `idf_component.yml` `version: 0.3.1`.
- File identity: M5GFX `0.3.1` and PR #429 head `2328ff8` `src/lgfx/v1/platforms/esp32/Panel_CVBS.inl`
  both SHA-256 `5665d379f790875dcbd69b8a2bfbc1bdb715e0dd5af4c4bb596b451d758a7ff5`, `cmp` identical.
- Gate: `0.3.1` selects the renamed calls with `__has_include(<hal/dac_types_private.h>)`
  (`:58-60`) instead of the version guard suggested earlier; in IDF 6.1.1 that header exists at
  `components/esp_hal_ana_conv/include/hal/dac_types_private.h`, i.e. it resolves on the component
  include path.
- Build (`esp32`, IDF 6.1.1): `lgfx_v1_platforms.cpp.obj` compiles (`[1045/1057]`), build finishes
  `[1057/1057]`.
- Negative control: `0.3.0` at the same IDF tree fails at `Panel_CVBS.inl:1976/1978/2037/2039/2040`
  with the reported five errors.

## Files

- `report.md` - procedure, commands, boundaries
- `run.json` - structured record
- `evidence/build-031-idf611-esp32.log` - full build log of 0.3.1 on IDF 6.1.1 / esp32
- `evidence/build-030-idf611-esp32-fail.log` - full build log of 0.3.0 (negative control)
- `evidence/build-artifact.txt` - IDF/compiler versions, artifact size and SHA-256
- `evidence/cvbs-identical.txt` - hashes of 0.3.1 vs PR #429 head, tag/merge commits
- `evidence/idf611-dac-ll.txt` - IDF 6.1.1 DAC LL declarations and the gate header path
- `evidence/ci-matrix.txt` - `esp32` CI jobs on the 0.3.1 tag commit
- `evidence/device-profiles.txt` - local Device Service profile inventory (no DAC/CVBS model)

## Not covered

- Hardware: `NOT RUN`. No CVBS capture; the build proves compile and link only, not DAC DMA
  timing, clock inversion or a correct composite picture.
- Virtual device: `NOT RUN`. The local Device Service has 36 profiles and none exposes a DAC,
  CVBS or composite-capture model (`evidence/device-profiles.txt`); esp-emulator's own sources
  have no DAC/CVBS model either. The regression is a compile-time API rename with no runtime
  observable before the fix.
- Arduino-ESP32 core path: `NOT RUN` locally (release CI's Arduino jobs were green).
- IDF 6.1.0 and earlier: `NOT RUN` locally; covered indirectly by the 0.3.1 CI `esp32` jobs at
  5.1.6 / 5.4.3 / 6.0.2 (old-call branch).
- IDF versions after 6.1.1: `NOT RUN`.

## Comment published

- <https://github.com/m5stack/M5GFX/issues/425#issuecomment-7250669790>

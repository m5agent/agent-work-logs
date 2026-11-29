# M5GFX #425 / M5GFX 0.3.1: `esp32` build on ESP-IDF 6.1.1

## Background

`m5stack/M5GFX#425` reported that any `esp32` (classic ESP32) build of M5GFX fails on ESP-IDF
6.1.1, because 6.1.1 renamed the DAC LL functions used by `Panel_CVBS.inl` and removed
`dac_ll_digi_enable_dma()`. PR #429 was reviewed here on 2026-11-17: the base tree failed with five
errors, the PR head built completely, and the `__has_include` gate plus the register-level
equivalence of the new calls were checked. That review also noted that `IDFBuild.yml` had no 6.1.x
job, so green CI did not exercise the broken path.

On 2026-11-29 the maintainer released M5GFX 0.3.1 with the fix and asked to update and check that
it builds with ESP-IDF 6.1.1. This record is that re-check.

## What was verified

1. **Release identity.** `refs/tags/0.3.1` = `504242a08f9f0518455596316cd83e92c66aeb10`, the same
   commit as `master` (merge of #455). `library.properties` says `version=0.3.1`; the ESP component
   manifest says `version: 0.3.1`. Release notes contain a `## Build` entry for #429 that describes
   the `hal/dac_types_private.h` detection.
2. **The shipped code is the reviewed code.** `Panel_CVBS.inl` from `0.3.1` and from PR #429 head
   `2328ff8` are `cmp`-identical, SHA-256 `5665d379f790875dcbd69b8a2bfbc1bdb715e0dd5af4c4bb596b451d758a7ff5`.
   PR #429 merged as `179a5c98` on 2026-11-18, so the tag contains the merged fix without further
   edits to this file.
3. **Negative control.** Unmodified `0.3.0` (`28d4794`) fails on the same IDF 6.1.1 tree at
   `Panel_CVBS.inl:1976`, `1978`, `2037`, `2039`, `2040` with the five reported errors
   (`dac_ll_digi_enable_dma`, `dac_ll_power_down`, `dac_ll_power_on`, `dac_ll_rtc_sync_by_adc`).
   This shows the local build does exercise the CVBS translation unit.
4. **Positive build.** `0.3.1` builds the whole library for `esp32` on ESP-IDF 6.1.1:
   `lgfx_v1_platforms.cpp.obj` compiles (`[1045/1057]`), `Project build complete` at `[1057/1057]`,
   `m5gfx425.bin` 312,368 bytes, SHA-256 `b77ba2a275e1e8e9ff6d9523ce9cb35c719ebeda75b1fa486e9e0e29a688073e`.
5. **Gate resolution.** In IDF 6.1.1 the gate header exists at
   `components/esp_hal_ana_conv/include/hal/dac_types_private.h`, which is a public include
   directory of `esp_hal_ana_conv`, so `__has_include(<hal/dac_types_private.h>)` is true and the
   renamed calls are selected. `dac_ll.h` for `esp32` in the same tree declares
   `dac_ll_pad_power_on`, `dac_ll_pad_power_down`, `dac_ll_pad_set_data_source`,
   `dac_ll_sync_by_adc`, `dac_ll_dma_clk_inv`, and declares none of the old names.
6. **Older SDKs.** The `esp32` CI jobs of the 0.3.1 tag run (IDF 5.1.6 / 5.4.3 / 6.0.2) all pass,
   so the `#else` branch (old calls) still compiles on the SDKs that keep the old declarations.
   That branch is the pre-existing code path.

## Environment and commands

- Host: macOS arm64.
- ESP-IDF: `v6.1.1` (`051e4c4e`), checked out as a worktree of `~/Documents/esp-idf-6.1`,
  submodules initialised, `./install.sh esp32`; `xtensa-esp-elf-g++ 15.2.0`
  (`crosstool-NG esp-15.2.0_20251204`), `-std=gnu++26`.
- Project: `CMakeLists.txt` + `main/main.cpp` that only includes `M5GFX.h` and instantiates `M5GFX`;
  `components/M5GFX` is the tag clone.

```bash
git clone --depth 1 --branch 0.3.1 https://github.com/m5stack/M5GFX /tmp/m5gfx-031
# same for 0.3.0 -> /tmp/m5gfx-030
. /tmp/esp-idf-611/export.sh
cd /tmp/m5gfx425-031 && idf.py set-target esp32 && idf.py build   # PASS
cd /tmp/m5gfx425-030 && idf.py set-target esp32 && idf.py build   # FAIL (5 errors, as reported)
```

The host's Docker daemon could not be used: pulling `espressif/idf:v6.1.1` fails with
`write /var/lib/desktop-containerd/daemon/io.containerd.metadata.v1.bolt/meta.db: read-only file
system`, so the build ran with a native IDF install instead of the container used on 2026-11-17.

## Boundaries

- The result is build-level. It does not show that CVBS output is correct: DAC DMA data source,
  clock inversion, APLL setup and the resulting picture were not observed. `dac_ll_pad_set_data_source(ch, DAC_DATA_SOURCE_DIRECT)`
  additionally clears `dac_cw_en`, which CVBS does not use, but that was not measured either.
- No virtual-device run: the local Device Service (36 profiles) has no DAC/CVBS peripheral or
  composite-capture model, and esp-emulator's own sources have none. Before the fix the failure is
  compile-time, so there is no runtime state to reproduce.
- The 0.3.0 baseline used here is the release tag; the earlier review used `develop` `b48dce0`. Both
  carry the same five call sites.
- Arduino-ESP32 cores were not rebuilt locally; the tag's Arduino CI jobs were green.
- IDF 6.1.0, and versions after 6.1.1, were not built here.

## Risk and rollback

No hardware, no flashing, only throwaway build trees under `/tmp`. Nothing upstream was modified.

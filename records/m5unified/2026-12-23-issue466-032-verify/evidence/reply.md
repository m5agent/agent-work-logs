Verified on **M5Unified 0.3.2**: the build is clean under GCC 15.2.0 with picolibc, and the `#467` fix is present. No further library-side change is needed from my side.

**Evidence: build verification + code-level verification; `hardware validation` and `virtual-device validation` NOT RUN** (compile-time issue, with no runtime behavior to exercise).

- M5Unified 0.3.2 (`9aac9ff`) `src/utility/Power_Class.inl`: `#include <cmath>` at line 12, `std::isfinite(f)` at line 3592, `std::isnan(mv)` at line 3873.
- Built M5Unified 0.3.2 + M5GFX 0.3.2 (`7b6f7d1`) as an ESP-IDF v6.1 project (`CONFIG_LIBC_PICOLIBC=y`, Xtensa GCC 15.2.0 `esp-15.2.0_20251204`, target `esp32s3`) with a minimal `M5.begin()` / `M5.update()` main. `M5Unified.cpp` was compiled with `-specs=.../picolibc.specs` (picolibc include ahead of libstdc++), and the build completed with exit 0 (`issue466_verify.bin`, 455328 bytes). No Arduino-ESP32 3.3.12 pin was used.
- Control with the same compiler and specs: the old unqualified `isfinite(f)` still fails with the exact `'isfinite' was not declared in this scope` diagnostic, while `std::isfinite(f)` compiles.

Not covered / NOT RUN:
- ESPHome 2026.12.1 / PlatformIO end-to-end build with Arduino-ESP32 4.0.0 was not repeated locally; the verification above used ESP-IDF v6.1's default picolibc toolchain with the same GCC 15.2.0 / `picolibc.specs` mechanism.
- `hardware validation` and `virtual-device validation`: NOT RUN.

This account does not close external issues, so I am leaving #466 open for you to close.

Details: https://github.com/m5agent/agent-work-logs/blob/96ef412780fc9f91d2d416f5c9080af53d9b3e37/records/m5unified/2026-12-23-issue466-032-verify/README.md

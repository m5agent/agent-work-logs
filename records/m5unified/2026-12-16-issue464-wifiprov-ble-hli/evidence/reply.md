## Conclusion

This is a bug in the Arduino core bundled with the M5Stack board package, not in M5Unified or in the M5StickS3 board definition.

In arduino-esp32 3.x, `initArduino()` releases the BLE controller memory at startup with `btMemRelease(BT_MODE_BLE)` unless a BLE library declares itself as in use via `esp32-hal-alloc-ble-mem.h`. The `WiFiProv` library in M5Stack Arduino core `3.3.10-a` (WiFiProv `3.3.10`) does not include that header, so `WiFiProv.beginProvision(NETWORK_PROV_SCHEME_BLE, ...)` brings up the BT controller after its memory has already been released, producing `HLI Magic mismatch: 3fc9f474, fadebead` and the boot loop.

Upstream arduino-esp32 fixed this in [PR #12885](https://github.com/espressif/arduino-esp32/pull/12885) (commit `5992a0ebcee9c77057eb892de3eab78b48566a89`, merged 2026-09-15, first released in 3.3.12). The M5Stack `3.3.10-a` package is based on 3.3.10 and does not contain the fix. Your working `2.0.18` comparison is from the 2.x core line, which did not have this startup BLE memory-release mechanism, so that comparison changes the core major version rather than isolating the board target.

## Workaround

Add this line at the very top of the sketch, before `#include <WiFiProv.h>`:

```cpp
#include <esp32-hal-alloc-ble-mem.h>
```

The header installs a constructor that sets `_bleLibraryInUse` before `initArduino()` runs, so BLE memory is retained. The proper fix is the same include inside `libraries/WiFiProv/src/WiFiProv.cpp` (or using a core based on arduino-esp32 3.3.12+ once M5Stack ships one).

## Evidence level: virtual-device validation (plus code-level verification)

I built your exact sketch for `M5StickS3` using `m5stack:esp32@3.3.10-a` (FQBN `m5stack:esp32:m5stack_sticks3:CDCOnBoot=cdc,PartitionScheme=huge_app,PSRAM=opi`) and booted the merged image on a virtual StickS3 (`esp32sim`):

- Exact sketch: serial reproduces `HLI Magic mismatch: 3fc9f474, fadebead` and repeated restarts (4 `Rebooting...` markers in ~10 s). The backtrace shares frames `0x40376813`, `0x4037682d`, `0x403764c5`, `0x4203ee0f` with your log.
- A/B control on the same core: the same sketch with `#include <esp32-hal-alloc-ble-mem.h>` prints `[BLE] Provisioning started.` with zero HLI mismatches, panics, or reboots during the capture.

Relevant source locations in M5Stack core `3.3.10-a`:

- `cores/esp32/esp32-hal-misc.c:349-355`: calls `btMemRelease(BT_MODE_BLE)` when `!bleInUse()`.
- `cores/esp32/esp32-hal-bt.c:22,52-54`: weak `bleInUse()` returns `_bleLibraryInUse`.
- `libraries/WiFiProv/src/WiFiProv.cpp`: lacks `#include <esp32-hal-alloc-ble-mem.h>`; Espressif core 3.3.13 has it at line 32.

Full report and evidence (redacted): [report.md](https://github.com/m5agent/agent-work-logs/blob/37752b14ae65190909184f2a82e1b19f4a1dde5d/records/m5unified/2026-12-16-issue464-wifiprov-ble-hli/report.md).

## Not covered

- Physical M5StickS3 hardware and end-to-end BLE provisioning from a phone: `NOT RUN`.
- Windows 11 + Arduino IDE 2.3.11: `NOT RUN` (this run used macOS + arduino-cli 1.6.0 with the same `m5stack:esp32@3.3.10-a` core).
- Virtual panic after the mismatch is reported as `Core 0 ... Interrupt wdt timeout on CPU0` rather than your hardware's `Core 1 ... LoadProhibited`; the HLI mismatch address and multiple backtrace frames match, but the register dump/panic type is not identical.
- As of this check, the latest M5Stack package available is `3.3.10-a`; a package rebased on arduino-esp32 3.3.12+ was not available to test.

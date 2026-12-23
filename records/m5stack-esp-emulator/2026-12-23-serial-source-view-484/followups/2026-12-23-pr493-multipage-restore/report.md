# Multipage serial restore verification

The previous workbench head replaced the cached view after the first page of a same-epoch restore. The reviewer observed 65,554 visible and copyable bytes before restore and 65,536 after the second page and its retry failed. The new controller regression also failed on the previous head. [Previous head](https://github.com/m5agent/m5stack-esp-emulator/commit/d80a4cfccc821bdf315ed4fd82660d49f40ad921)

The workbench now stages the replay per channel and keeps serving the committed display segments to the pane and Copy. The replay cursor advances independently, and the last page swaps in the complete capture. The changed-epoch regression still clears the cached bytes and rereads from zero. [Implementation](https://github.com/m5agent/m5stack-esp-emulator/blob/ac000d759cafac9b6c3c04927066f798b41a816c/platform/web/serial-channel-state.js#L145) [Commit point](https://github.com/m5agent/m5stack-esp-emulator/blob/ac000d759cafac9b6c3c04927066f798b41a816c/platform/web/serial-channel-state.js#L247)

## Chromium and host verification

Build the host-only site with `python3 platform/tools/build_public_site.py --output <export> --base-path /showcase/`. Set `M5_PUBLIC_SITE` to that export and `PLAYWRIGHT_CHROMIUM_EXECUTABLE` to the Chromium bundled for the locked Playwright version, then run `npm --prefix platform/tests test`. All 39 checks passed. The multipage fixture aborted offset 65,536, held its retry while checking the pane and raw clipboard, then either aborted or released it. Both final results matched the original 65,554 bytes. The exact Download file was verified after removing the request fault. [Chromium regression](https://github.com/m5agent/m5stack-esp-emulator/blob/ac000d759cafac9b6c3c04927066f798b41a816c/platform/tests/test_public_workbench_browser.mjs#L1146)

`npm --prefix platform/tests run test:contracts` passed with Node 22.23.5 after an initial browser audio waveform failure on Node 22.14.0. The controller covers unchanged and same-size replacement data plus a split UTF-8 character at the page boundary. [Controller regression](https://github.com/m5agent/m5stack-esp-emulator/blob/ac000d759cafac9b6c3c04927066f798b41a816c/platform/tests/test_public_session_controller.mjs#L1170)

Focused Python serial, Device Service and Tab5 reruns passed 264 tests. The full platform run completed 2734 tests with 11 skips. The initial Device Service run hit the host free-space reserve. The reruns used the documented `M5_SERVICE_MIN_FREE_BYTES` environment setting at 128 MiB for the isolated processes. Runtime coverage, the peripheral catalog, QEMU profiles, project snapshot, and PR scope passed.

## Virtual-device validation

An isolated native esp32sim Device Service booted Chain Captain with MicroPython v1.26.1. The merged serial stream, UART0 and USB Serial/JTAG reported 2, 1 and 1 ROM banners. UART0 displayed the prompt, echoed each byte of `1+2`, and produced `3` after Enter. The serial wait, board probe and crash endpoint checks passed, and raw channel receipts matched the serial evidence ZIP members. The guest then executed `print('Z'*69000);print('multipage-tail')` through UART0 to cross the 65,536-byte boundary.

Chromium opened the running guest capture. The session was stopped with its history retained, and a separate Device Service reopened the same on-disk session. With the same capture epoch, its first serial page succeeded and both requests for offset 65,536 were aborted at the browser. The pane, clipboard and subsequent raw download each matched the full 69,769-byte capture. The workbench, isolated service and browser were closed after verification. Firmware, flash, runtime and capture hashes are recorded in the [evidence summary](evidence/chain-captain.summary.json).

## Scope and rollback

Physical hardware, browser-WASM firmware and the full guest matrices were outside this run. Reverting the platform commit restores the previous replay behavior.

# PR #493 review follow-up

The reviewer held a serial polling response in Chromium. At head `8b1a6c4441297e3fb2901304ece5c6a5d3fbcb82`, the workbench saved a 65,578-byte prefix of a 135,060-byte USB capture, the clipboard paths replaced byte `FF` with a Unicode replacement character, and Share failed when the Clipboard API was absent. Those failures are observations of the earlier head.

Commit `07d4ebbd4bcb06844715bcb65c624ec5d5a4f480` reads the selected source's byte count and pages the existing raw serial API from offset zero. The export stops at that byte count even if the guest keeps writing. The workbench shows progress while paging and reports failure without emitting an incomplete file. Valid UTF-8 remains readable across page boundaries. Invalid bytes and NUL appear as reversible `⟦HH⟧` escapes, and a literal opening bracket is doubled. The native range and both clipboard paths carry that representation. Download writes the binary bytes. Share restores the manual URL when the Clipboard API is absent.

## Chromium workbench

The browser suite used an export of the platform sources with an HTTP fixture. The expanded fixture held polling at 65,578 bytes and separately held the download's second page before releasing it. The workbench showed progress with no file while the export was blocked. It saved all 135,081 fixture bytes with polling still blocked, including CRLF, valid multibyte UTF-8, malformed sequences and NUL. Decoding the selected text and both clipboard results reconstructed the entire visible byte prefix, including `FF`. An empty export page produced a visible incomplete-log error and no file. With the Clipboard API absent, Share produced a manual URL without credentials and without an error banner.

## Native virtual-device validation

The isolated Device Service ran stock MicroPython v1.26.1 on Chain Captain using the same pinned esp32sim runtime as the original record. The merged, UART0 and USB Serial/JTAG streams contained 2, 1 and 1 ROM banners. UART0 produced the `>>> ` prompt and echoed each character of `1+2` before Enter. The guest returned `3`. The wait route reported running, all six board probe properties stayed consistent, and the crash route reported no panic. The three ZIP serial members matched the raw API bytes and the session stopped with evidence retained. Firmware, runtime and capture hashes are in the [native evidence summary](evidence/chain-captain.summary.json).

## Host contract attempts

The first Node contract run stopped with an unhandled `AbortError` during the QEMU adapter teardown fixture. The fixture passed standalone, then the second full run stopped at its Unit-state assertion with a `null` observation. The third run stopped at the Chromium PWM audio waveform assertion. The fourth run completed the chained tests through `FALLBACK_STYLES_PASS 6 devices`. Its outer shell rejected the exit-status assignment after npm completed. The fifth run used the same npm command directly and exited zero. The serial controller contract also passed standalone.

The 57 focused Python tests passed. The full Python suite reported `Ran 2720 tests` and `OK (skipped=11)`. The four repository validators and PR scope check passed.

## Reproduction

Use Node 22.23.5, Python 3.12.14 and Chromium. Set the native runtime and firmware inputs to the files matching the hashes in the evidence summary. Run from the platform checkout at the fixed commit.

```sh
npm ci --prefix platform/tests
python3 platform/tools/build_public_site.py --base-path /showcase/ --output "$SITE"
M5_PUBLIC_SITE="$SITE" npm --prefix platform/tests test
npm --prefix platform/tests run test:contracts
PYTHONPATH=platform/tools:platform/tests python3 -m unittest \
  test_serial_channels test_observation_store test_device_api_sweep_inventory \
  test_device_service_crash test_regression_guest_readiness \
  test_device_service.DeviceServiceUnitTests.test_serial_readiness_and_evidence_bundle \
  test_device_service.DeviceServiceUnitTests.test_esp32sim_console_keeps_serial0_merged_and_retains_each_source
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
for validator in runtime_coverage peripheral_catalog qemu_profiles project_snapshot; do
  python3 "platform/tools/$validator.py" --check
done
PYTHONPATH=platform/tools M5_ESP32SIM_RUNTIME_DIR="$NATIVE_RUNTIME" \
  python3 "$REPLAY_SCRIPT" "$EVIDENCE_DIR" "$FIRMWARE"
git diff --check
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
```

The native command uses the [original reproduction script](../../code/verify_serial_sources.py). The Chromium fixture checks the web workbench with controlled HTTP responses. Physical hardware, browser-WASM firmware execution and a complete guest matrix were NOT RUN. The retained capture must remain accessible through the service when downloaded. Revert the follow-up commit to roll back the browser changes.

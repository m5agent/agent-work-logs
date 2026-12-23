# Serial source views for #484

ESP32-S3 ROM output on Chain Captain is mirrored onto UART0 and USB Serial/JTAG. The primary console presents both sources in receipt order. The new selector reads the existing retained captures independently. It starts with the default console and labels it as merged when the native session carries both sources. The byte cursor, stream ingest, readiness checks, probes and crash processing use their existing paths.

The native workbench requests both UTF-8 text and the original chunk bytes. The selector owns independent offsets and streaming UTF-8 decoders. Select and Copy use the displayed text, including CRLF and terminal newlines. Download uses the original bytes already read for the selected channel. Older clients keep the existing serial response unless they request the additional byte data.

## Native virtual-device validation

Use the platform revision linked in the [record](README.md), the esp32sim runtime pinned at `3266dad3a5a506ff530ff2752d913a9bff5560ca`, and the verified S3 ROM. Download the [stock ESP32_GENERIC_S3 MicroPython v1.26.1 image](https://micropython.org/resources/firmware/ESP32_GENERIC_S3-20250911-v1.26.1.bin) and verify the input digest against the evidence summary. From the platform checkout run the [native reproduction script](code/verify_serial_sources.py) with two arguments, an empty evidence directory and the firmware image. Set `PYTHONPATH=platform/tools` and `M5_ESP32SIM_RUNTIME_DIR` to the verified runtime directory. The script owns an ephemeral loopback server and state, uses restricted guest networking, captures evidence before stopping, and leaves retained history for inspection.

| Observation | Result |
| --- | --- |
| Merged console | 705 bytes, two ROM banners |
| UART0 | 428 bytes, one ROM banner |
| USB Serial/JTAG | 277 bytes, one ROM banner |
| Marker and REPL | Create-time prompt, each character of `1+2` echoed before Enter, result `3`, both wait forms satisfied |
| Probes and crash | Six QOM properties at the same board path before and after serial reads, no panic |
| Evidence and cleanup | Three byte-exact serial ZIP members, ZIP integrity check, ended and retained session |

The script sends the character bytes through the guest UART controller via the native runtime control channel. The stock firmware and the production serial receive and HTTP paths therefore produce the capture. The Browser HTTP fixture is a separate run.

## Browser contract

Export with `python platform/tools/build_public_site.py --output .work/public-ux-contract-site --base-path /showcase/` and run `npm --prefix platform/tests test` with Playwright and Chrome available. The workbench reported `PUBLIC_WORKBENCH_BROWSER_OK 35 checks`. An early run with the wrong site prefix timed out at initial render. The corrected export exposed Chromium omitting the final CRLF in the rendered selection string. The copy handler now reads the original selection range, and the rerun verified selection, selected-text copy, Copy button and byte-exact download for all three views.

The narrow Node test also exercised a UTF-8 character split across page boundaries, a capture beyond 64 KiB, and recovery of the original invalid UTF-8 byte in the download. The five serial API tests cover default reads, ACLs, unknown or absent captures, offsets and retained history.

## Host checks

Python 3.12.14 and Node 22.23.5 passed 57 focused Python checks, 51 documentation checks, the Node contract suite, and all four repository validators. The first Node contract run lacked Playwright in the isolated checkout. Once the dependency was available, an audio waveform check failed once and passed standalone and on the full Node rerun. That rerun also included the touch teardown check, which had initially found that the serial event handlers were outside the harness's expected section. The serial handlers now sit together. The first full platform run collected 2,720 tests with 11 skips and one failure. The status page exceeded its 450-line limit. The compact status edit passed all 51 documentation checks.

The focused test command from the platform checkout is:

```sh
PYTHONPATH=platform/tools:platform/tests python -m unittest \
  test_serial_channels test_observation_store test_device_api_sweep_inventory \
  test_device_service_crash test_regression_guest_readiness \
  test_device_service.DeviceServiceUnitTests.test_serial_readiness_and_evidence_bundle \
  test_device_service.DeviceServiceUnitTests.test_esp32sim_console_keeps_serial0_merged_and_retains_each_source
PYTHONPATH=platform/tools python -m unittest discover -s platform/tests -p 'test_docs*.py'
npm run --prefix platform/tests test:contracts
git diff --check origin/main HEAD
python platform/tools/check_pr_scope.py --base origin/main --head HEAD
```

## Earlier native attempts

The service rejected the initial network option before launching a guest. With restricted networking, the first marker request succeeded while the session was still booting, and the validation script was updated to separately require the running transition. A later readiness query using a literal CRLF timed out because the existing readiness text reader uses universal newlines. The successful run used a newline marker on that route and verified CRLF in all raw serial and download checks.

## Validation boundaries and rollback

Physical hardware and browser-WASM firmware execution were NOT RUN. The task only exercises the native serial selector, so there was no full guest matrix. Revert the platform commit to remove the UART0 view and additional raw-byte response option. Capture files and their consumers use the existing retention rules.

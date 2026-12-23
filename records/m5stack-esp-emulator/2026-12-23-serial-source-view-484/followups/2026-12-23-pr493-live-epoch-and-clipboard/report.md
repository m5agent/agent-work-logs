# PR 493 live serial capture and clipboard follow-up

On [the reviewed head](https://github.com/m5agent/m5stack-esp-emulator/commit/226b0559bf99255de542c0cf1749e80743eaf3c5), a reset from `old\r\n` to `new\r\nnext\r\n` retained the old cursor of 5. Both the live view and Copy returned `old\r\nnext\r\n`. The workbench now observes `serial_epoch` from session metadata and serial receipts. A new epoch clears all channel buffers, invalidates stale requests, and starts reading from byte zero. The Node contract tests which response sees the reset first and confirms that switching channels cannot recover a buffer from the old capture.

The reviewed head also wrote a text-only fallback when Chromium denied the custom binary clipboard write. Copy now writes both clipboard flavors in one Clipboard API call and shows a visible error on rejection. The Chromium fixture injects a `NotAllowedError` for the binary flavor and verifies that the clipboard sentinel survives both Copy entry points. Byte-exact consumption requires the `web application/octet-stream` flavor or the raw log download.

## Browser and virtual-device validation

Chromium reported `PUBLIC_WORKBENCH_BROWSER_OK 36 checks`, `SERIAL_LIVE_RESET_OK`, and `SERIAL_CLIPBOARD_DENIED_OK`. Both Copy entry points returned 65,578 original bytes when permitted, including invalid UTF-8, ANSI and CRLF. The fixture verified partial escape and surrogate selections, trailing incomplete UTF-8, an exact 135,081-byte download while live polling was blocked, and no download when a page was missing or its epoch changed. The reviewer Node fixture checked 435 selection ranges and recovery of the new first line.

Virtual-device validation used stock MicroPython v1.26.1 on Chain Captain and the pinned esp32sim runtime in the [native summary](evidence/chain-captain.summary.json). Merged, UART0 and USB Serial/JTAG produced 2/1/1 ROM banners. The guest displayed `>>> ` before input, echoed `1+2` one byte at a time through UART0, then printed `3` after Enter. Create-time readiness, both `/wait` marker forms, six unchanged QOM board properties and `/crash` with no panic were verified. All three capture files in the evidence ZIP matched the API results byte for byte. The session was stopped with evidence retained.

## Reproduction

Run from the platform revision linked in [the record](README.md). The [native replay script](../../code/verify_serial_sources.py) takes an empty evidence directory and the firmware image. Use the runtime and firmware hashes in the native summary.

```sh
npm ci --prefix platform/tests
python3 platform/tools/build_public_site.py --base-path /showcase/ --output "$SITE"
M5_PUBLIC_SITE="$SITE" M5_PUBLIC_UI_OUT="$BROWSER_EVIDENCE" npm --prefix platform/tests test
npm --prefix platform/tests run test:contracts
PYTHONPATH=platform/tools:platform/tests python3 -m unittest \
  test_serial_channels test_device_service test_tab5_device_service \
  test_device_api_sweep_inventory test_system_api_sweep_inventory
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_docs*.py'
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
for validator in runtime_coverage peripheral_catalog qemu_profiles project_snapshot; do
  python3 "platform/tools/$validator.py" --check
done
PYTHONPATH=platform/tools M5_ESP32SIM_RUNTIME_DIR="$RUNTIME" \
  python3 "$REPLAY_SCRIPT" "$EVIDENCE_DIR" "$FIRMWARE"
git diff HEAD^ HEAD --check
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
```

## Platform regression

The local Python run collected 2,721 tests with 11 skips. Four assertions failed because the default Node 26 executable rejected `--experimental-default-type=module`. All three affected test methods passed on Node 22, including both subtests under the runtime contract. The GitHub job at the pushed head passed the full platform suite with its pinned Node 20, plus the platform validators and Node contracts. [GitHub platform-contracts job](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/51265188181/job/158356479837)

## Limits

Chromium used HTTP fixtures. Firmware ran in the native Device Service. Physical hardware, browser-WASM guest execution and full guest matrices were NOT RUN. The first documentation run detected a stale generated snapshot after the API guide changed. The regenerated snapshot passed all 51 documentation checks.

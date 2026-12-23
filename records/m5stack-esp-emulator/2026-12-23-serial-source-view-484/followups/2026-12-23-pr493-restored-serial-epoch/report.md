# Serial capture restoration

At baseline [`76c15812`](https://github.com/m5agent/m5stack-esp-emulator/commit/76c1581247bfb6f77d6423b2310a8b8a1cfed69e), an open workbench had read `old\r\n` at epoch 1. The capture was replaced and regrew at epoch 3. After a Device Service restart the retained Tab5 fixture restored as failed and exposed the new bytes at epoch 0. The controller dropped the lower epoch, stopped terminal polling and left `old\r\n` visible and copyable.

The service now atomically records the next epoch in the session directory before opening the capture for truncation. An epoch write failure leaves the previous capture and its epoch available. The browser clears cached sources and resets the cursor when it first observes a restored session, including older persisted history with a lower or reused epoch. Serial receipts still fence stale responses and multipage downloads still abort if the capture changes.

## Verification

The reviewer replay used real Device Service restoration and the actual workbench controller with retained Tab5 fixture bytes. An epoch 1 reader saw a final snapshot and serial receipt at epoch 3 on the fixed path. Removing the epoch record exercised legacy restoration at epoch 0. Both terminal polls started at byte zero and gave the view and Copy the 11 bytes `new\r\nnext\r\n`. The controller tests also check an equal legacy epoch, cached-source invalidation and stale receipt rejection. Chromium checked byte-exact clipboard output on the lower-epoch terminal transition.

An additional loopback replay abruptly exited the first Device Service fixture process after capture replacement. A successor process used the same API address and retained state directory. The production HTTP client and polling controller requested offset 0 after restart and returned the replacement bytes for both saved and legacy epochs. The first harness run hit a session ownership 404. Supplying the fixture owner digest allowed the authorized replay to pass.

Chromium passed 36 checks, including in-process reset, denied binary clipboard writes with a raw-download option, incomplete UTF-8, byte-exact selection and Copy, and rejection of a download across an epoch change. The reviewer Node oracle also passed 435 selection ranges. The first Node contract run used the system Chrome and failed the existing Web Audio waveform assertion. The complete suite passed with Chromium 156.0.8078.4.

Virtual-device validation on Chain Captain used stock MicroPython v1.26.1, restricted networking and the pinned esp32sim runtime. The merged, UART0 and USB Serial/JTAG captures had 2, 1 and 1 ROM banners. UART0 showed the prompt before input and echoed `1+2` one byte at a time. Enter returned `3`. The readiness and `/wait` checks passed, six board probe properties stayed identical, and `/crash` reported no panic. All three ZIP entries matched their serial API captures byte for byte. The session was stopped with evidence retained. The native evidence records firmware, Flash, runtime and archive hashes.

The focused Python suite passed 390 tests. The full platform suite ran 2734 tests with 11 skips. The runtime-coverage, peripheral-catalog, QEMU-profile, project-snapshot, whitespace and PR-scope checks passed.

## Reproduce

Run at the fixed platform revision with the versions in the record.

```sh
PYTHONPATH=platform/tools:platform/tests python -m unittest \
  test_tab5_device_service.Tab5ServiceTests.test_serial_epoch_survives_service_restart_after_tab5_capture_replacement \
  test_serial_channels test_device_api_sweep_inventory
node platform/tests/test_public_session_controller.mjs
python platform/tools/build_public_site.py --output .work/public-ux-contract-site --base-path /showcase/
npm --prefix platform/tests test
npm --prefix platform/tests run test:contracts
```

Set `PLAYWRIGHT_CHROMIUM_EXECUTABLE` to the pinned Chromium executable. For the native run, set `M5_ESP32SIM_RUNTIME_DIR` to the verified esp32sim runtime directory and run the [native reproduction script](../../code/verify_serial_sources.py) with an empty evidence directory and the [MicroPython image](https://micropython.org/resources/firmware/ESP32_GENERIC_S3-20250911-v1.26.1.bin).

The Tab5 restart used saved fixture bytes. Physical hardware, live Tab5 guest restart, browser-WASM firmware execution and full guest matrices were NOT RUN. Revert the platform commit to restore the previous cursor behavior.

# Reproduction code for M5GFX #457

The three sketches are Arduino-ESP32 3.3.13 (`esp32:esp32:m5stack_tab5`) programs
linked against the PR-head M5GFX library.

- `probe457/probe457.ino`: `setBufferCount(2)`, checks the allocated count and
  pointers, draws blue into buffer 0 through M5GFX, fills buffer 1 red, shows
  buffer 1, then draws green through M5GFX and shows buffer 0. Prints the
  markers `SHOW_B1`, `SHOW_B0`, `PROBE_DONE`.
- `probe_default/probe_default.ino`: no `setBufferCount`; checks the default
  path (one buffer, null second/third pointers, memory delta).
- `probe3/probe3.ino`: `setBufferCount(0)` and `setBufferCount(9)` to check the
  1..3 clamp, then allocates three buffers.

Build (from a directory containing `libs/M5GFX` = PR head):

```sh
arduino-cli compile --fqbn esp32:esp32:m5stack_tab5 --libraries ./libs \
  --build-path probe457/build probe457
```

Run through the internal Device Service with `run_device_probe.py`; it uploads
the merged BIN, creates a Tab5 `esp32sim` session, captures a frame 1 s after
each serial marker, and deletes the session. The script reads the endpoint from
`DEVICE_SERVICE_API` and does not embed it.

The compiled images and captured frames are not committed; their SHA256 values
are in `../evidence/build-info.txt` and `../evidence/frame-colors.txt`.

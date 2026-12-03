# Device Service live UIFlow2 source

The program runtime allowlists omitted native board profiles. The source bootstrap composes an inert `boot.py` into the exact uploaded UIFlow2 image and initializes the board’s actual REPL route. Programs then execute through the emulated controller in the same guest. Tested S3 firmware uses UART0 through MicroPython’s `dupterm`. ESP32-C6 and ESP32-C61 use USB Serial/JTAG.

USB Serial/JTAG now advances receive packets after the current packet is consumed and acknowledged. CoreMatrix progressed through raw-paste upload but the bytecode-loader canary timed out. Its source-only admission uses a finite nonce exchange and leaves bytecode entrypoint admission disabled.

Use `POST /sessions` with `runtime=esp32sim`, `program_mode=uiflow-live`, and a pinned uploaded UIFlow2 base. Wait for the session to run, submit a script that draws text and prints a fresh nonce through `POST /sessions/{id}/program`, and read serial and the frame before collecting the evidence ZIP and stopping with `purge=0`.

The first PaperS3 label probe returned a nonce with a blank frame. The follow-up selected the e-paper text mode, bracketed drawing with `startWrite` and `endWrite`, and rendered “UIFlow REPL”. The initial receive timeout preceded the nonce in the retained serial stream. The default Tab5 path reached boot logs and an I²C diagnostic without the bootstrap marker.


## Follow-up verification

All 18 requested profiles returned a guest nonce on a qualified reference.
Seventeen displayed text. NanoC6 has no framebuffer in the profile.
Tab5 rendered “UIFlow REPL” using official UIFlow2 v2.5.4. The supplied v2.5.5
image continued to miss the bootstrap marker with the ST7123 panel and
with the extended timeout on the default panel. Those failures remain open.

CoreMatrix also repeated its source probe after restarting the same state.
The Python platform suite completed 2,621 tests with 11 skips.

[Follow-up evidence](evidence/follow-up-summary.json)

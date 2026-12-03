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


## Profile module and getter sweep

The same Device Service path admitted and ran source on 39 UIFlow2 profiles.
Thirty-eight completed the module inventory and 59 sampled import, init, or
getter observations per profile. PaperColor reached the first `M5.begin()`
call in the sweep and did not return within 105 wall seconds. A fresh finite
control script returned a nonce and read the display width on that same base.
This localizes the open case to initialization and leaves its cause unresolved.

Atom Echo, AtomU, and EchoS3R initially raised a UART driver error in the
service-injected boot script. Using their built-in UART REPL fixed the boot
and the three profiles completed the getter probe on the same firmware bases.
Core2 and Fire v2.6 completed after allowing more time for their UI calls.

ImportError and AttributeError record what the guest firmware exposed. A
returned getter, an inactive Wi-Fi or BLE interface, or an imported module
does not establish peripheral data-plane behavior. The remaining parameter
combinations and fixture-dependent operations still need device-specific tests.

[Module results](evidence/module-getters-summary.json) · [Guest probe](code/module-getters.py)


## Release and open cases

The host change merged at `05a6c33466478dd5eb560ba3df2df6b349895dec`.
The staged source and exact native binaries repeated CoreMatrix nonce and frame
validation. The resident switches await a passing fork CI run.

PaperColor also returned a nonce from a draw-only script, while the retained
frame stayed blank. The next reproduction should compare the firmware’s
`M5.begin()` peripheral transactions with the documented board path before
attributing the stall. The stock Tab5 v2.5.5 bootstrap timeout likewise remains open.

CoreS3 and StackChan returned both ALS getters, the display count and display
index, the LED count and external button state. This ran one documented
argument case for `M5.getDisplayIndex(board)`. No sensor input was varied.

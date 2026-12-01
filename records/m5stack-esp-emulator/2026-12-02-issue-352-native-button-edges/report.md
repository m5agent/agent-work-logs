# #352 Native button chords and double-clicks

The exact MidMod 0.2.0-plus2 merged image SHA-256 is `d94b7a680d213675194631a34e0109a9d3a8eaf75dc9c5af9df3620d9162d5ae`. Its 8 MiB normalized flash SHA-256 is identical. Both isolated native sessions reached the MidMod READY marker. The host candidate is `d17f2caa04598fb127822a63d359f27a77b2d635`. The packaged runtime is pinned to fork `aafa4dfa7da9e36e9deacdbf2683b47d7d4588c9` with the existing service-control overlay. The executable and overlay SHA-256 are in the receipt.

| Request | Earlier native service | Candidate |
|---|---|---|
| A+B chord | HTTP 409 `not_supported_on_runtime` | HTTP 200 and four ordered GPIO edges |
| A double-click | HTTP 400 `invalid_input` | HTTP 200 with two GPIO37 pulses |
| B double-click | HTTP 400 `invalid_input` | HTTP 200 with two GPIO39 pulses |

The original semantic dispatch admitted physical buttons only on StopWatch. The same edge path now uses board input metadata and existing native mappings. Unavailable or shared edges produce an HTTP 409 `unsupported_input` before dispatch, and standalone inputs retain their existing behavior.

The A+B chord applies the default 450 ms host hold, with A then B applied and B then A released. The original guest's active-low GPIO37 and GPIO39 were both low in its virtual trace, with 20.000 ms of simulated press skew. The measured guest-time active intervals were 520.006 ms on GPIO37 and 480.006 ms on GPIO39. Both double-clicks used 120 ms host press/gap/press waits, with 140.005 ms for each interval in the simulated trace. The native command boundary and host waits are distinct clocks. The frame changed during the sequence, and the result covers the GPIO edges and input acceptance. MIDI output and full app interaction coverage were NOT RUN.

A diagnostic using the bare fork executable was rejected by its service command handler. The successful replay uses the manifest-verified packaged executable with the real existing button-control overlay. Its test-only launcher enabled VCD observation. Physical hardware was NOT RUN. Both replay sessions and listeners stopped. Raw firmware, session metadata and waveforms stay in private storage.

Python 3.12 platform validation completed successfully. Ran 2617 tests in 236.770s. The host change adds coverage for StopWatch, StickC Plus2, Basic v2.7 and StackChan with negative cases on unavailable and shared inputs and existing keyboard coverage.

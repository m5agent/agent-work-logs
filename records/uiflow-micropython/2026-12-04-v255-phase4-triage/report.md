# UIFlow2 v2.5.5 Phase 4 triage

Status **PARTIAL**. Source tag commit `2d611096d6fa7b8729d16129e175490e06b010c6`. Reconstructed 259 FIRMWARE and 1,576 DOC rows from the board checkpoints using the sweep classifier. The Markdown candidate export displays only 120 signatures per class. Checked 186 open and closed GitLab issue titles across two pages and inspected #13. Existing guest captures were used. A fresh guest run and physical checks were NOT RUN.

| Root cause | Candidate rows | Disposition |
| --- | ---: | --- |
| UserDisplay class used as a receiver | 754 | HARNESS. The export is a constructible type, with `user_panel_make_new` in `m5stack/cmodules/m5unified/m5unified_gfx.c:485–502`. `tests/display/user_lcd.py:5–33` creates a configured instance. The cited Display docs use `M5.Lcd`. The class-call TypeError precedes any panel access. |
| Widgets and ADF Recorder instance methods called on the class | 704 | HARNESS. Construct the real receiver before invocation. The Recorder buffer method is bound in `m5stack/cmodules/adf_module/audio_recorder.c:814–836`. |
| Synthetic DOC argument values | 98 | HARNESS. The probes pass integers in place of fonts, buffers, strings and RF payloads, a two-element RTC tuple and spreading factors outside 6–12. The relevant display, mic, speaker, RTC and LoRa pages describe the corresponding argument contracts. |
| CAN constructor prerequisites | 20 | EXPECTED. `docs/source/hardware/can.rst:18–24` requires a pin pair and controller 0. `m5stack/libs/hardware/can.py:30–41` reads the supplied pin pair before calling the native driver. |
| Button callback event validation | 50 | CONFIRMED as a low-priority enhancement. `mpy_m5btn.cpp:72–112` ignores an unknown integer event ID and returns None. A string in the same call does not establish how a supported event handles non-callables. |
| Other FIRMWARE acceptance rows | 209 | REVIEW. The collector treats every return from a synthetic invalid input as a defect. For example, drawing accepts string paths and negative sentinels, and an unknown key can return False. Individual behavioral contracts and postconditions are required before filing the remaining rows. |
| Synthesized keyword calls on positional builtins | Outside DOC total | HARNESS. These errors are routed to HARNESS upstream of DOC by the collector. A verbatim documented keyword call needs its own check. Mic and button examples already have fixes tracked in !597. No additional verbatim keyword mismatch confirmed. |
| S-12 port Vbus and current getters | Carried over | DUPLICATE #13 and EXPECTED on non-ESP32 targets. `mpy_m5power.cpp:299–313` returns None before bus access. `docs/source/system/power.rst:93–104` already states this at the release tag. Monitor channels use indices 0–5. |
| N-01 PNG guest panic | Carried over | SIMULATOR-SUSPECT / NEEDS-HARDWARE. The AtomS3 capture has a panic and backtrace. No matching firmware ELF or symbol map was located, so decoder attribution and the provenance of the fault address remain unresolved. |

## Runner fixes

1. Resolve and construct instance receivers using typed per-board fixtures. Record missing constructors or attachments as skipped prerequisites. Keep the onboard display singleton and UserDisplay constructor distinct.
2. Read C binding macro and argument tables before generating keyword trials. Check exact code-block invocations independently and preserve their literal argument names and order.
3. Seed positive cases with actual font objects, strings, buffers, valid tuples and legal enum and pin values. Stop marking generated calls as documented because the callable appears in a reference page.
4. Give negative probes explicit expected exceptions or return values and check state or output. Distinguish intentional no-op, False, optional defaults and coercion from state corruption.
5. Split invalid button event IDs from non-callable callbacks. Use a known supported event and a real button input to test callback registration and delivery.
6. Emit an uncapped machine-readable candidate inventory. Keep each case ID, board, receiver setup, exact call, observed trace and classification.

## Execution evidence

Existing virtual-device validation for `M5.BtnA.setCallback(255, 'str')` on AtomS3 returned None for both positional and keyword cases. Matched both CSV case IDs to the retained guest serial evidence. Base image SHA-256 `ad176cde55bf1c25740a30385529ff6ffd1af608c0f985a77579f5db0e8b0550`, effective image SHA-256 `89ffd1c143f2f5236ba0e567265a6e09f896d2c1e2d3f9d9c2004cc7d021fe0e`, esp32sim profile `m5stack-atoms3`, runtime SHA-256 `fb9d035cef1af5858374f566d0d45197a62e8fdf12390a95abe808ed63050b3b`. Retained session stopped. No panel output or physical signal is asserted.

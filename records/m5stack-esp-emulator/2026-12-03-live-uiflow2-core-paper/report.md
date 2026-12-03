# UIFlow2 live source delivery follow-up

## Findings

- **M5GO v2.6 — PASS.** The catalog marked UIFlow2 as unsupported, so the
  native runtime's live-program admission excluded the board. Enabling the
  catalog flag allowed the official v2.5.5 base to run the guest nonce and
  render the text in the framebuffer.
- **Tab5 v2.5.4 — PASS.** The cached reference and uploaded manifest can
  compose identical Flash bytes with distinct provenance. The existing
  immutable firmware store rejected the conflicting context. The bootstrap
  now binds the explicit base ID into its source. A regression test covers both
  contexts in one store. The official v2.5.4 upload returned a nonce and
  rendered text after `M5.begin()`.
- **Tab5 v2.5.5 — FAIL.** With its official image, stock startup showed the
  v2.5.5 application. Live source boot emitted the bootloader and an I²C
  diagnostic, then missed the bootstrap marker. The I²C diagnostic also
  appears in stock mode. A diagnostic adding `M5.begin()` before the marker
  also timed out. The remaining root cause is unresolved.
- **PaperMono — PASS on replay.** The short test returned from both fill
  operations and rendered text. The original campaign script also completed
  with a longer completion deadline. The SSD1677 reported 20 refreshes and
  no pending busy deadline. The earlier timeout occurred after the program
  entered the guest. A stuck busy pin did not reproduce.
- **PaperColor — PASS on replay.** The exact v2.5.5 image returned from `M5.begin()`.
  A short draw sampled the panel before text was visible. A longer draw
  completed its e-paper transaction and rendered text after ED2208 busy
  cleared. The panel reported three completed refreshes and 360000
  bytes written. The diagnostic then raised AttributeError because the
  MicroPython binding lacks `waitDisplay`. The final session printed a fresh
  nonce, returned from initialization and drawing, and rendered text after
  the host observed the ED2208 leave busy state.

## Reproduction

Use the native runtime pinned by the host repository. Upload and import the
firmware on the Device Service, then create a fresh `runtime=esp32sim`,
`program_mode=uiflow-live` session. Bind `base_firmware_id` and
`expected_base_sha256` to the imported manifest. Wait for program admission,
submit the matching script from [code](code/), and observe the guest's serial
markers. For PaperColor, wait for the panel controller's busy property to
clear before sampling the framebuffer. Collect the evidence ZIP before
stopping with `purge=0`.

Physical hardware validation was NOT RUN.

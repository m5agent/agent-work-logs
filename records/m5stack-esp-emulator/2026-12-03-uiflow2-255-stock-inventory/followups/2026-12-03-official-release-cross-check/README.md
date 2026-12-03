# Official release artifact cross-check

The updated inventory covers 44 devices. 34 reached the UIFlow2 startup
screen or original REPL with v2.5.5. Five runs remain partial and five models
lack an unambiguous official image in the reviewed sources.

The public GitHub release images for Atom Echo and AtomU each reached a
MicroPython prompt and matched the official release asset digest. The
original StickC Plus reached its UIFlow2 screen with a tag build whose bytes
matched the M5Burner listing shared with StickC Plus SE. The earlier AtomU
M5Burner image used listing version v0.1 and showed UIFlow2 v2.5.4 at boot.
It remains in the evidence history.

StickC Plus2 passed a controlled display and Button A probe. The guest
reported its button edge after injected Button A and the captured framebuffer
was red. AtomS3, Core2 and CoreS3 reported the display API marker. The broader
interface matrix remains partial. Tab5 and CoreMatrix passed stock startup
but their controlled bootstrap retries failed before executing a probe.

- [Updated inventory](inventory.md)
- [Stock evidence](evidence/stock-summary.json)
- [Controlled probe evidence](evidence/probe-summary.json)

[Input follow-up](evidence/input-followup-summary.json) confirmed a guest button edge on AtomS3 and exact (40, 38) touch readback on Core2 and CoreS3. The StackChan calibration hold yielded a white follow-up frame and remains partial.

[System probe follow-up](evidence/system-probes-summary.json) confirmed calendar progression on Core2, NVS committed integer readback on StickC Plus2, and a one-shot Timer callback on AtomS3. These checks cover the exercised APIs on those virtual targets.

The bundled UIFlow2 coder example in `docs/m5ui/label.md:93–97` imports
`M5Label` from the module, then references the unbound name `m5ui`.
The original import pattern raised NameError in a fresh CoreS3 virtual
guest. The corrected probe imports the module and uses the default parent.
It rendered the expected label. The example's later `page0` reference
also lacks a definition in the shown snippet.
[Documentation reproduction](evidence/m5ui-doc-summary.json)

# CoreS3 Audio Module and signed MAC16 regression

Chromium replayed the three exact Audio Module examples in the CoreS3
UIFlow2 v2.5.3 workbench. Firmware SHA-256
`b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.
The optional M-Bus ES8388 and GPIO expander configured I²S0. The two
playback examples fetched and imported the official `66.wav` into guest
LittleFS after SHA-256 verification. The release ships the manifest and
fetch URL.

The original 44.1 kHz WAV captured through I²S0 at 16 kHz correlated
0.988153689 with the reference resample. The signed range was −15,550 to
13,429, with zero clipped samples. I²S and Web Audio PCM matched byte for
byte. Pause and resume preserved the whole nonzero sequence after a
roughly 968 ms gap. The recorder played 47,994 nonzero samples with a
733 Hz peak. The detached original emitted zero PCM. All Workers and
AudioContexts closed.

Two instruction regressions exercise the FIR routine's MAC16 operands and
its signed ACCHI read. The previous interpreter returned 32767 where the
correct signed shift returns −3. Its mixed-halfword multiply returned 22
where MULA.DD.HL must return −15. The new behavior follows the Xtensa
instruction definitions. A 44.1 kHz diagnostic tone that previously
showed 1,998 clipped samples now spans −6,001 to 6,000 with zero clipping.

The separate stock Speaker example and guest touch both matched the full
120,586-sample reference clip with correlation 0.9999993603. The prior
RUI3 and GPIO originals and all three ADV CAP radio pairs also passed.

The full fork gate passed 2,072 workspace tests, both Clippy lanes, the
source-built WASM, four sentinels, CoreS3 15/15 and ADV 11/11. Tab5
reported 25 PASS, one existing DOCS-DEFECT and two NOT RUN. The first
workspace invocation lacked the pinned P4 co-simulation input. All ten
cases passed when those fixtures were restored and the full suite reran.
The host passed 2,605 platform tests with 11 skips, the browser contracts
and the catalog and scope checks. This is virtual-device validation on the
local candidate, with hosted verification queued for a Pages release.

[Exact sources, manifests, firmware and signal measurements](evidence.summary.json)
· [Cadence Xtensa ISA MAC16 reference](https://www.cadence.com/content/dam/cadence-www/global/en_US/documents/tools/silicon-solutions/compute-ip/isa-summary.pdf)
· [Official Audio Module examples](https://github.com/m5stack/uiflow-micropython/tree/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/module/audio)

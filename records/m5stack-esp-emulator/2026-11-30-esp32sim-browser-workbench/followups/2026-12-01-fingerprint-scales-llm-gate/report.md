# CoreS3 Fingerprint2, Mini Scales and Module LLM browser gate

## Virtual-device validation

The browser candidate is host `31fa63c82d141b2552b822cda087c7c02681884b`, fork `c8d1c5f648b43c1c049cfe2ea1fbe43b4df981a7`,
based on the published browser fixture milestone `b4f231005cf48d8d3d539929f711ff04c3bb4c8b`.
The source-built WebAssembly SHA-256 is `2b568b6ca12ffa730c4747f9e8dd2791e3452c200de7a0163efb48ae97f42efa`.
Chromium ran the original sources on the CoreS3 UIFlow2 v2.5.3
workbench image SHA-256
`b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.

| Group | Originals | What the guest did |
| --- | ---: | --- |
| Unit Fingerprint2 | 3 | With synthetic UART samples, enrolled and deleted slot 0, detected an alternate sample, recognized the enrolled pattern, verified 130 image raster samples and moved a 7,262-byte template through UART2 and LittleFS. |
| Unit Mini Scales | 2 | Displayed 125 g after a Port A ADC change. The original calibration flow wrote gain 20.0, tared 25 g and displayed 150 g after a follow-up ADC sample. |
| Module LLM Blockly project | 1 | Loaded the full original Code Preview, showed the wait state, attached the existing Port C UART companion, displayed the two scripted replies and rejected a delivery after detach. A fresh session started detached. |

The first five originals are Python matrix rows. The Module LLM case is an
additional Blockly project. A plain CoreS3 with no Mini Scales consistently
reported the missing Unit. The plain CoreS3 Fingerprint2 template original
remained waiting for its UART. Browser sessions closed their Workers.
The data paths use synthetic ADC, waveform-free voice results and synthetic
fingerprint data. Physical sensing and external inference are outside scope.

## Native regression

The four sentinels matched baseline guest serial hashes and instruction
counts across three trials. CoreS3 and Cardputer-ADV ran the pinned docs
firmware and checked their actual controller outputs. Tab5 used the
previously verified original four C6 ESP-Hosted boot assets and the
equivalent compatibility-stub address.
[C6 recovery and validated fixture identity](https://github.com/m5agent/agent-work-logs/blob/a6a4785d084ddf5237f477c8fb7ef2eec14c16f2/records/m5stack-esp-emulator/2026-11-30-esp32sim-browser-workbench/followups/2026-12-01-combined-workbench-fixtures-gate/report.md)

## Reproduction

Build the pinned runtime at the fork SHA above and export the matching
host. Start each CoreS3 preset, load its official source and click Run.
Use the guest touch controls, sample chooser or ADC field as appropriate.
For Module LLM, attach after the guest waits, submit the default scripted
results and detach. Verify each case from the guest LCD and the controller
state queries. The [machine-readable evidence](evidence.summary.json)
includes the original hashes, touched inputs, guest frame hashes, raw
UART markers, case-level verdicts and Worker cleanup.

# Pages production upload failed after the browser gate

GitHub Actions run 46600179493 tested host `85425b058044df54aaa11091a85ec76ab177cfbb` with fork `d9b9e92bfc924aa2ac10ea540f516a3893fa96c8`, manifest `6d84b2a567eaeb5043a549184a48206681f4ad5ddbbe83a18414db607835edaa` and esp32sim WASM `25f6ff561be80e494aa8c245fa38d28207708a99e75c89215577b4d3b0e7ce8e`.

The full serial browser gate ran all 122 planned cases. All 50 required cases passed. The frozen QEMU-WASM diagnostics recorded 68 PASS and four FAIL. No cases were NOT RUN. [Retained browser acceptance artifact](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46600179493/artifacts/15479253202)

| Frozen QEMU-WASM diagnostic | Observed failure |
| --- | --- |
| StickC UIFlow button | Guest input observer timed out during startup. |
| Atom Lite UIFlow button | The guest session changed before the next observation. The browser also logged an undefined input bridge error. |
| PaperS3 UIFlow editor | The Worker rejected an unaligned access during the reset phase. The earlier mono framebuffer and editor Interrupt checks completed. |
| PaperS3 UIFlow button | The guest did not report the touch release within the observation window. |

The required official CoreMatrix UIFlow2 stock case ran through the esp32sim default, with input Flash SHA-256 `0bfbe5a4acb467d93a7ded2186a4f73adea37511869328b563c15ab73163a018` and padded Flash SHA-256 `5562f685a8f3ed07d04ec7d7f58fa4435be8438fbf135c6fd61ff6e906783c07`. The 16×16 frame contained 36 lit pixels, the quickstart displayed 38, and the input sequence captured nine frames. The guest Worker count dropped from one to zero. The required repaired Cardputer-ADV button check also passed.

At 11:00:27 UTC the preview step failed when GitHub Actions could not resolve the CreateArtifact endpoint. The workflow recorded `ENOTFOUND` before beginning preview transfer. The preceding acceptance artifact completed successfully, and the Pages artifact and deployment steps were skipped. The public site still served the prior manifest `e3bdfd2b9c086ed2b7eb43e99391561710c68f30c33c4ec4a3a5c8290c78c8d4`. [Failed production run](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46600179493)

The replacement standard production run uses main `5980404495e86d6a4b1d2786cc31542f701e8ff2` and the same browser pin. Between these commits the public site workflow, browser source, exporter and QEMU recipe trees are identical. The fixed earlier QEMU reuse artifacts were unavailable, so the retry rebuilds both runtimes before running the full gate. [Replacement production run](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46632795639)

These are CI virtual-device results. Hosted guests on this candidate were NOT RUN because the failed workflow did not deploy. Physical validation was NOT RUN. [Source, counts and report digests](evidence.summary.json)

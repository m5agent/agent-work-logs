# CoreMatrix stock Pages gate

The prior release step inherited the stock test’s QEMU-WASM expectation while following the board link. PR #335 changes that link to esp32sim. On the fresh export the old engine settings opened the esp32sim deep link, then timed out waiting for QEMU-WASM cross-origin isolation before guest startup. The runner checks picker visibility before asserting the QEMU-WASM default, and the picker is collapsed on this route. The required step now explicitly expects esp32sim and follows the board link. The QEMU-WASM stock observer explicitly selects the frozen QEMU-WASM profile and is a non-blocking diagnostic. The runner’s fallback also expects esp32sim.

[Host commit](https://github.com/m5agent/m5stack-esp-emulator/commit/a19d3a17859cf330053a065754e2276d873dcaf3) · [PR #335](https://github.com/m5agent/m5stack-esp-emulator/pull/335) · [Original rebase qualification](report.md)

## Virtual-device validation

The checked-in exporter produced a fresh mixed export at the Pages path prefix with the pinned esp32sim, both QEMU-WASM targets, LittleFS, and the generated documentation SD fixture. The export manifest SHA-256 is `03d1440b46b0fb4d74655e68bb50fe30f0f771c31a03b02e649234696f689435`. The stock file was downloaded through the workflow step and matched the previously qualified v2.5.4 SHA-256 `0bfbe5a4acb467d93a7ded2186a4f73adea37511869328b563c15ab73163a018`.

Both commands were run in workflow order with their declared engine and follow-default values and the system Chrome hardware-rendering configuration. The stock runner served the export on an owned ephemeral loopback port.

| Case | Result |
| --- | --- |
| Required deep-link run | Esp32sim selected from the CoreMatrix link. Stock boot, 36-pixel cross, 216 USB REPL bytes, nine button states, and 38-pixel quickstart passed. |
| Frozen QEMU-WASM diagnostic | Explicit QEMU-WASM override booted the same image. All 11 RGB565 frame hashes matched esp32sim. |
| Cleanup | Chrome DevTools reported zero live Workers after Stop in both lanes. |
| Host | 2606 Python tests ran with 11 skips and zero failures. Node contracts, four source validators and PR scope passed. |

The [summary](evidence/pages-stock-gate-summary.json) preserves firmware, runtime, report and frame hashes, guest markers, inputs and Worker counts. Local paths and per-session identifiers were omitted. Hosted Pages execution, deployment, service rollout and physical hardware were outside this run.

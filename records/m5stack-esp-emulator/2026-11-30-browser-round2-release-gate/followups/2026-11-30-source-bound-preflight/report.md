# Source-bound browser preflight

On PR #296 head `7f37913a5993db7fbd44a6bc73676033b1f53351`, the new Device Service catalog changed twelve exported JSON assets. The local candidate was rebuilt and the checks were rerun on manifest `9fc8e44e278593be4482bdf964a2d0c65c49bbff153f8bddbe90d57f3463d687`. [PR #296](https://github.com/m5agent/m5stack-esp-emulator/pull/296)

Local Chrome browser-WASM virtual-device validation passed eight cross-origin guest checks, thirteen esp32sim default-board probes, and the stock CoreMatrix guest. All five synthetic Canvas controls passed after the host-only runner was pointed at a fresh evidence directory. Its first invocation stopped before Chrome because the evidence path already existed.

The K132 UIFlow2 v2.5.4 frame showed the DEVELOP tile after an observed GPIO0 pulse of 140 guest ms. The embedding runner observed one Worker running and zero after Stop. The exact input and runtime Flash digests, frame hashes, input edges, default probe receipts and stock CoreMatrix cleanup are listed in the [preflight summary](preflight-summary.json).

The hosted preview built both frozen QEMU targets, exported the workbench and passed the esp32sim guests and stock CoreMatrix stages. The local and hosted runs each execute the serial mixed release gate. The hosted C61 WASM digest `a47da51dcc4b45f76e33756e87d256b4e9de53f214660fb1d80150cac4cac008` differs from the local C61 artifact. Each run retains its own exact asset identities. [Hosted preview](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46342172399)

PaperDIY remains a required QEMU-WASM case. The previous hosted receipt shows successful cancellation of the pre-reset Python program, a new console epoch and a second ROM boot, followed by an engine Worker failure before the new `M5_UIFLOW_WORKBENCH_READY` marker. It recorded no low-level exception. Fallback cleanup terminated all Workers. The hardware-reset check waits for readiness on the new console epoch. [Earlier hosted receipt](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/45930498931)

Full release verdict and live verification are pending. Physical hardware validation is NOT RUN.

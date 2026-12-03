# Native button and live delivery

The staged artifact SHA-256 was `21f33bbbe42bfb92f3c376dc2950448988127b541da81ab6c00d90ffd58c26e3`.
It rejected button input with HTTP 409 on an isolated Device Service.
Rebuilding the same source revision and the same service overlay produced
`f2adb865e2014e1d61356feda075a38f60e37040361e7418d394bba792b04e11`.
The same AtomS3 tap produced press and release at the guest. The exact staged
build-provenance discrepancy remains unknown.

The merged fork PR head `85c52b53114194bf5dd4c661bd8ac2b4b2eda7ac` passed the
same-service program and input check on all three boards. The complete rollout
package's ESP32-S3 executable SHA-256 was
`17ca41ee3181fa0a296ecb548eb0c6d7a3cf5a772fa02c94f5fb8466f04a7151`.
The host PR pinned the tested revision by an immutable tag and merged after both
CI checks passed.

To reproduce, build the pinned service runtime using
`scripts/bootstrap-esp32sim-runtime.py`, start an isolated Device Service with
that runtime, and run `tests/uiflow2_interface_matrix/run.py` with
`--runtime esp32sim`, the v2.5.5 image and the probe and input files in
[code](code/). Use `btn_a.py` and `button.json` on AtomS3 and StickS3, and
`btn_power.py` and `power.json` on CoreS3. The guest prints `MATRIX_READY`
after live source delivery and `MATRIX_PASS` after the observed button event.
All sessions stopped after evidence capture.

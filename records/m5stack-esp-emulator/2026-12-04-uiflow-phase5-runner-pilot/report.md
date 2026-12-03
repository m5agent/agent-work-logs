# Basic v2.7 sweep runner pilot

Phase 4 showed constructor rows were being overwritten by same-name class rows. This could make methods run against exported types in place of initialized receivers. Generated keyword and synthetic invalid cases also produced errors without establishing an API contract.

The proposed runner preserves constructor rows, uses binding evidence to enable keyword cases, and records explicit expectations for the two button registration probes. It records a missing receiver or an unattached external panel as a precondition. Stalled invocations are retried with one case in a fresh session.

## Reproduction

Start an isolated Device Service with the repository-pinned esp32sim runtime. Run this probe with the campaign inventory and the stock 4 MiB Basic v2.7 image. Match the image and runtime hashes in the evidence summary.

```sh
python3 tests/uiflow2_interface_matrix/sweep.py \
  --inventory <inventory> --source-root <release-tag-checkout> \
  --device basic-v27 --firmware <basic-v27-4m.bin> \
  --token-file <control-token-file> --out <output-directory> --limit 120
```

The guest reported the idle state of Button A and the session reached stopped after evidence capture. This is a registration and return-value pilot. Button input delivery, external fixtures, framebuffer correctness and exhaustive coverage are outside this record.

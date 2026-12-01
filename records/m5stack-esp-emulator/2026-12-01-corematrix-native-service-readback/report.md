# CoreMatrix native Device Service readback

Device Service commit 196e944c1cee43e74e8b607eb3add3dd9491b003 used native esp32sim 3d84a44a70543157ef7cdcff8963b2d3df3b2a96.
The build used the service control patch and verified both binaries, the
pinned ROMs and the Tab5 C6 fixture assets.

- The staged and live CoreMatrix stock canaries omitted the runtime and
  selected esp32sim. The guest reported CM_BOARD 152 16 16. The stock cross,
  drawn rectangle and QuickStart Hi matched the expected 16×16 pixel sets.
  The guest handled a 216-byte USB console line and completed the following
  program. A/B/C inputs and combined states matched guest output and PM1
  GPIO bits. The live watcher catalog reported CoreMatrix as creatable.
  Both sessions exported evidence and released their leases and mutable Flash.
- Tab5 touch and stereo playback, PaperColor startup and StackChan startup
  reached SIM_VERIFIED in staged reviews, one check at a time. A separate
  CoreMatrix guest returned 210 fresh frames during those checks.
  The live Tab5 replay also reached SIM_VERIFIED. Every replay disabled submission.
- CoreMatrix's shadow review reported E_NO_SIM_PROFILE and
  target_mapping_absent during model admission. Its device code is absent
  from the installed reviewer, and the eight qualified routes remain in use.

## Reproduction

Use the UIFlow2 v2.5.4 stock image from the CoreMatrix device manifest. Build
the locked runtime with scripts/bootstrap-esp32sim-runtime.py and flags
--with-c61 --with-classic --with-tab5. Run the esp32sim oracle in
tests/firmware/corematrix_backend_feasibility/run_stock_service.py using the
stock image. Its validate helper can also target a running isolated Device
Service with the same stock cache and runtime-omitted request.

These are virtual-device results. Physical hardware, CoreMatrix radio and a
qualified CoreMatrix reviewer execution are outside the verified scope.

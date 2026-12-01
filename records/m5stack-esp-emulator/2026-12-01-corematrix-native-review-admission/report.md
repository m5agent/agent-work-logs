# CoreMatrix native reviewer admission

The saved-job request previously reached E_NO_SIM_PROFILE because the
product code had no mapping. M5Burner's device catalog returns CORE_MATRIX.
After mapping, the planner must use esp32sim capabilities because the
review worker's legacy catalog reports the QEMU path as unavailable.
Ordinary replay jobs normalize absent network options to an empty map.

Set corematrix.startup to esp32sim in the existing flag-controlled reviewer
map and install the CoreMatrix overlay on the pinned reviewer with the
existing pacing overlay applied. The candidate admits a ready native
startup path with standard flash, serial and screenshot evidence. An
explicit network request, network claim or custom validation plan does
not enter that route.

Two serial replays each used the official UIFlow2 v2.5.4 and original
Arduino display Flash. The exact M5Burner product code was in the saved
snapshot, both plans and sessions reported esp32sim, all four jobs reached
SIM_VERIFIED, and submission was disabled. The patched reviewer suite
passed all 380 tests. This record covers virtual devices and the startup
review only.

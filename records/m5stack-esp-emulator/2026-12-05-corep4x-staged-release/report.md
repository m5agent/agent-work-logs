# Core P4X release qualification

Platform merge `237f4c2916a89ad88c16e109a0ebafdb477a3a67` and esp32sim `28f532aa4a137dc37cabb4912bb3ffac7f52d023` were staged in an isolated checkout. [Platform integration](https://github.com/m5agent/m5stack-esp-emulator/pull/416)

The checked-in `scripts/bootstrap-esp32sim-runtime.py` recipe built the native and P4 executables with classic, C6, C61, Core P4X and Tab5 support. Its runtime manifest hashes were verified against the executable and ROM bytes. The staged native lane used dedicated state and ran cases serially. Each session collected serial, framebuffer and an evidence ZIP before stopping with `purge=0`.

Core P4X used the display, touch and UserDemo images from the pinned firmware archive. The display rendered all six color bars. The touch firmware reported a tap at 240,240 and the frame changed. A drag in UserDemo reached Function. The original display case collected frame and serial, and a separate session confirmed accepted input on the same display firmware. CoreS3, Cardputer-ADV, Tab5, Core2 and AtomS3 showed non-uniform frames after boot and accepted input through the service.

The resident reviewer failed readiness after restart because its launcher inherited a missing source path. Restoration used the original live source and executable fallback QEMU assets. Health checks confirmed that all three listeners were restored and idle. The staged process was stopped.

Live firmware canaries, Pages publication, online Chrome checks and physical hardware validation were not run. The hosted workflow was dispatched in unpublished preview mode. [Actions run](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/47379634717)

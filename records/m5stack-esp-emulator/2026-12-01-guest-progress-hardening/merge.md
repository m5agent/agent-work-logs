# Merge verification

| Pull request | Merge commit | Gate |
| --- | --- | --- |
| [esp32sim #2](https://github.com/m5agent/esp32sim/pull/2) | `bad0596ccbf9581124b4a381e17709cc675e5481` | Cargo workspace 1,932 passed, 116 ignored. No CI checks or unresolved review threads. |
| [m5stack-esp-emulator #350](https://github.com/m5agent/m5stack-esp-emulator/pull/350) | `48488b95cd7c5cfee1677f2f09a6acb096f98e47` | GitHub platform-contracts and network-namespace-policy passed. No unresolved review threads. |

The host suite ran 2,615 tests with 11 skips under Python 3.12.14 and Node 20.20.2. The first run with Node 26 failed four browser contracts because the Node flag used by those contracts was unavailable. The targeted checks and the full suite passed on CI's Node major version. Runtime coverage, peripheral catalog, QEMU profiles, project snapshot, whitespace and PR scope checks passed.

Both merge commits were verified on the destination branches. No deployment was performed.

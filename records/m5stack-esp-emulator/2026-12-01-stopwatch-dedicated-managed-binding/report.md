# Dedicated StopWatch managed reviewer worker

Virtual-device validation used an isolated Linux ARM64 worker running esp32sim
in interpreter mode. The separate binding requires the exact saved StopWatch
image and admitted NVS, and fixes the isolated review-sta DHCP profile. The
existing managed worker still handled a saved Core2 2048 review. The reviewer
used saved snapshots with submission off for every replay.

| Serial trial | Reviewer result | Runtime and network |
| --- | --- | --- |
| StopWatch 1 | SIM_VERIFIED | esp32sim interpreter, same-guest review-sta PASS |
| StopWatch 2 | SIM_PARTIAL / E_SIM_REPEATED_RESET | esp32sim interpreter, same-guest review-sta PASS |
| Core2 control | SIM_VERIFIED | QEMU through the original binding |
| StopWatch 3 | SIM_VERIFIED | esp32sim interpreter, same-guest review-sta PASS |
| StopWatch 4 | SIM_VERIFIED | esp32sim interpreter, same-guest review-sta PASS |

The initial partial recorded two guest reboots after an ESP-IDF sys_evt task
stack overflow during association. The cause of the stack overflow remains
open. The final three jobs ran serially while a separate native CoreMatrix
guest served 250 serial and framebuffer observations. The load session
stopped at the end. Both workers drained and the qualifying second instance
stopped. The original worker process identity matched before and after.

- Fork commit `d9b9e92bfc924aa2ac10ea540f516a3893fa96c8`
- Interpreter SHA-256 `fc3447f1fe23c8a1785d06bbbe7f74c6fcd497a514eb93e8877696ee79bdca63`
- Sealed payload SHA-256 `0b3883cf59a5f4021a7ab79f410b0183c7ba308046aaa32788ac1ffa497cb46c`
- Original StopWatch SHA-256 `606aac7831cb4ca2bd45fdac40f0755fc918d1c7772caeaafa7965ef72c64bac`
- Admitted NVS SHA-256 `6e1f5296e41a7f2a3ed94e2898d030e10d259cb6d9e2f0fbef90d6f6c87974fd`
- Original Core2 SHA-256 `41db3680f167565dc3ba06e30493e5bb9d6985ee2c5c9e7706940d003a1fdcaa`

Run the pinned reviewer overlays in the order described in
`platform/tools/review_profiles/README.md`. Use saved snapshot replays of the
two firmware hashes and confirm the execution plan and session agree on runtime.
Check that the StopWatch network evidence says same_guest, then drain the
secondary lease and verify that the Core2 binding is still the legacy one.

Issue #238 remains open for saved-app navigation and operation. The network
verdict here covers the isolated configured station and same-session DHCP.

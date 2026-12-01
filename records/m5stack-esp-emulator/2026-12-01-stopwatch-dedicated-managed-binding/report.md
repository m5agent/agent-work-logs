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

## ARM64 package rebuilt on 8ab86940

The dedicated sealed worker rebuilt from `8ab86940e20a3c87e00faafc6e09aa1812146431` and applied the
Device Service control overlay. In the one overlapping CoreS3 hunk, the
build retained the new UART fixture condition and the previous servo accessor.

- Linux ARM64 interpreter SHA-256 `f53f97aff432a609ebd95f5b7aeb3cc0945467796f12db1b3354b541899491e0`
- Sealed payload SHA-256 `3f42690fcb72b90a3cbef3b72f631838c1f2f2104ca95d90ab019b4ffdadaca8`
- Guest Device Service source `124890ad604fa0f6804a7c203b18ff9381a89c89`
- Resolved service-control overlay SHA-256 `0d92dd14f47c6d54edc2585fe7ddbf8542cf493dbf7a7aaed5ba0d901466e978`

The sealed instance rejected six altered requests for a different image,
board, runtime, normalized firmware, NVS or DHCP profile at scope admission.
The legacy Core2 job returned SIM_VERIFIED on QEMU through the original
binding. The two exact StopWatch jobs returned SIM_VERIFIED and SIM_VERIFIED
with the interpreter identity and original saved inputs. All ran serially
while a separate live-like Device Service guest served 246
serial and framebuffer observations. Submission was off. The load session
stopped and the secondary worker drained. The original worker process
identity was unchanged. See the [trial receipts](evidence/8ab86940-trials.json).

The saved application navigation and operation contract for #238 remains open.

# Tab5 Overpass Device Service qualification

The native Device Service in [PR #353](https://github.com/m5agent/m5stack-esp-emulator/pull/353) pins esp32sim to
`f0c9dc2cb9f8aeaa2744c01e1dd859ab5d2937ea` using `m5-milestone-issue-345-20261201`. The fork now
owns guest-progress retirement accounting. The remaining overlay retained
the service control changes and was rebuilt from the published tag.

## Virtual-device validation

The merged host source was `3e5d5122149da186362b557f4325e8bc2f95f9dd`. The same original Tab5 Overpass
firmware and erased-Flash normalization were used in the isolated stage and
after cutover. Both requests omitted runtime and selected esp32sim. Both
rendered an Earth tracker screen at 720 × 1280, logged the mapped Earth
texture and speaker startup, advanced the guest retirement count with zero
resets, exported hash-verified evidence, and stopped with history retained.

| Check | Isolated stage | Resident |
| --- | --- | --- |
| First multicolor frame | 6.55 s, 1210 colors | 6.79 s, 1218 colors |
| Frame evidence | [Summary](evidence/stage-overpass-summary.json) | [Summary](evidence/live-overpass-summary.json) |
| Tab5 startup reviewer | PASS guest health and observation, manual review for missing claim inventory | Same verdict, zero submission events |
| Runtime-omitted watcher | StackChan PASS | [StackChan PASS](evidence/live-watch-summary.json) |

The exact original Overpass SHA-256 was `22796cb81f121d286b2ec2c73134770d72c4379e32b08d24a71f7ae0491c8dfe`.
The normalized flash SHA-256 was `dc91b45f9ad778ab71f3483c130b77f44fc10e75eac1db7804ceacec710f0ccf`.
The ARM64 P4 runtime SHA-256 was `5127910e8602623023ff3e5ad9cf1143b64b4c9303fbdd04126553c8c0fc3929`.
The ESP32-P4 ROM SHA-256 was `948f2c7d108d04a9c3a982f9c1c498fb17f2c4a68abc51f87782592034d7ce44`.
The prior [fork validation](../2026-12-01-legacy-xesppie-fix/report.md)
covered the workspace suite, both Clippy lanes, sentinels, CoreS3, ADV and
Tab5. The host ran 2,615 platform tests with 11 skipped, four validators, PR
scope, and both CI jobs. The first local host attempt selected Node 26 and
four browser-contract checks failed on the removed Node flag. The same
tests passed with CI's Node 20. Physical hardware, RF and orbital network
functionality were NOT RUN.

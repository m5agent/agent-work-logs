# Core P4X live cutover and Pages release

Platform `237f4c2916a89ad88c16e109a0ebafdb477a3a67`, esp32sim
`28f532aa4a137dc37cabb4912bb3ffac7f52d023`. Core P4X was staged and qualified
first; this record covers the resident cutover, an isolated post-install
replay, and the Pages publication.

## Resident cutover

The three resident listeners were idle before the switch: no active sessions,
no leases, and no queued or running reviewer jobs. No newer rollout or main
commit had been deployed since `237f4c29`.

The cutover used the staged rollout's `cutover.py`, the same mechanism as
earlier releases. It drained the reviewer and primary first, then replaced the
primary launcher process, the LAN gateway launchd job and its plist, and the
reviewer launcher, in that order. Preflight passed before any change.

| Listener | Before | After |
| --- | --- | --- |
| Primary Device Service | pid 73921, `20261203-atom-stackchan-microphone` | pid 83172, `237f4c29-native-corep4x` |
| LAN gateway | pid 73902, `500c662d-native-issue-363-20261202` export | pid 83199, `237f4c29-native-corep4x` export |
| Reviewer Device Service | pid 73832, `20261203-atom-stackchan-microphone` | pid 83261, `237f4c29-native-corep4x` |

The reviewer failure from the staged attempt did not recur: the staged
candidate launcher points at the pinned Core P4X source, and the installed
`run.sh` matches `candidate-18853.command` byte for byte.

Verification after the switch:

- health returned ready and idle on all three listeners;
- the running primary and reviewer point at the release source, and their
  esp32sim directories are the release `native-esp32sim`;
- `esp32sim` and `esp32sim-p4` hashes match the release manifest
  (`d720fafe…`, `937baec2…`), and every ROM ELF matches its manifest entry;
- all three catalogs list `corep4x` with `backend_ready=true` and
  `creatable=true`, frame 480 × 480, runtime `esp32sim`;
- the LAN gateway serves the release export: `sessions.html` and
  `devices/esp32-p4/corep4x/device.json` match the release-site bytes, and the
  proxied catalog lists Core P4X;
- the reviewer config is unchanged (`config.json` SHA-256 before and after
  `813cdba3…`), and its submit guards are unchanged: `auto_submit=true`,
  `auto_submit_statuses=[manual_review, done]`, `submit_by_default=true`,
  `submit_enabled=true`, `submit_max_age_hours=48`, cutoff
  `2026-12-01T10:00:00Z`;
- the reviewer launcher diff is limited to the release source path, the
  esp32sim runtime and ROM directories, `PYTHONPATH`, and the browser export;
  no token, lease, capacity or submit setting changed;
- launchd shows the gateway and reviewer jobs healthy.

Rollback was prepared and every path in `rollback-command.txt` existed. It was
not used.

## Isolated post-install check

A separate instance was started from the installed rollout on an agent-owned
port with its own state directory, then stopped afterwards. The Core P4X
display case ran in a dedicated `/api/v1` session:

- firmware `37de37e3…` from the pinned archive;
- runtime identity reported commit `28f532aa`, P4 binary `937baec2…`, P4 ROM
  `90e723f7…`, board `m5stack-corep4x`, 16 MiB Flash and 32 MiB PSRAM;
- the 480 × 480 frame PNG SHA-256 was `96667b15…`, equal to the staged
  qualification frame, and serial reported `board_M5 CoreP4X` and
  `board:31`;
- the evidence ZIP was collected before stopping with `purge=0`; the listener
  closed and no guest or Worker remained.

This is virtual-device validation. It does not establish physical panel,
touch, power or RF behavior.

## Pages publication

See the run log below. Tags use `pages-YYYYMMDD-<sha>`.

## Boundaries

- The cutover keeps the release-time browser export for the primary and
  reviewer; it does not change the Pages build.
- The inherited primary launcher still points its frozen QEMU and `esp-emu`
  overrides at an older product-series rollout directory that is no longer
  present. This predates the cutover, does not affect the esp32sim path, and
  was not changed here.
- Physical hardware and the full guest matrix were NOT RUN for the live
  switch; coverage comes from the staged gate on the identical rollout plus
  the isolated post-install display replay.

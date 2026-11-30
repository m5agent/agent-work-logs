# CoreS3 Modbus TCP Workbench gate

Virtual-device validation used the original CoreS3 UIFlow2 v2.5.3
workbench firmware `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.
The browser source-built runtime SHA-256 was
`2b568b6ca12ffa730c4747f9e8dd2791e3452c200de7a0163efb48ae97f42efa`.
The fork is based on the integrated Fingerprint2 and Mini Scales milestone.

- The original client completed a full eight-function Modbus TCP sequence
  through a per-session peer on the existing restricted network controller.
  The detached original raised `EHOSTUNREACH`.
- The original server returned holding register 1000 as 258, received a
  write to 4660 and returned 4660 on the next read. The guest LCD showed
  both values. A detached peer request was refused and the two frame
  captures matched.
- The same export passed the existing plain TCP server and client, WLAN AP
  and MQTT original positive and detached controls. All 12 Workers closed.

The release workspace rerun passed 2,070 tests, both Clippy lanes, four
sentinels in three trials, CoreS3 15/15, ADV 11/11 and 25 Tab5 checks.
Tab5 retained its existing one source defect and two unavailable cases.
The initial workspace input was missing the pinned P4 co-simulation
firmware. The first sentinel attempt lacked the exact Pocket Tank model.
Both data inputs were restored and the relevant paths reran.
The host passed 2,605 platform tests with 11 skipped, Node browser contracts
and the repository validators.

Start each Modbus TCP preset and load the official source. On the
server, use the workbench's read, write and read controls, then inspect
the guest LCD. Repeat with a generic CoreS3 to remove the preset. The
[result summary](evidence.summary.json) gives both exact source hashes,
runtime and firmware identities, observed MBAP replies and frame hashes.
Hosted replay remains pending.

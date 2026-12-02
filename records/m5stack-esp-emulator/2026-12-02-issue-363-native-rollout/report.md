# Issue 363 native rollout

[Host PR #364](https://github.com/m5agent/m5stack-esp-emulator/pull/364) merged as `500c662d7a8db15380bacd796b6ed2daebd20e09` after both CI checks passed. The native package pins `55fb180ee98ba8881c1465b58cf143fa35a506e0` with executable SHA-256 `09e04c74f1f1afd2c616ecdb9a8c3d1f0ab78a0111044d0663b1685e9dcac3f1`. The deployed browser asset manifest stayed byte-identical. The reviewer control process and configuration matched the pre-cutover readback.

The primary and gateway switched first, followed by the review Device Service. All three returned 37 devices with identical per-role catalog projections before and after the cutover. The live StackChan watcher selected esp32sim with the runtime field omitted and passed 14/14 checks. Existing stopped session history remained readable.

On StickC Plus2, app `4c26a137200ecdfb6378fd95ba033eb789e39e561939f6822cb47204b44eb4a9` in merged flash `3fada7917c0f89c1e4a7783d472b4efad7eb4fee259ceb60731f956452e6860f` showed the BLE advertising indicator, “Waiting for a client…”, and 75% battery. The same frame appeared 60.381 guest seconds apart with zero resets. The session evidence was downloaded before stopping the session with history retained. This is virtual-device validation. Physical hardware, RF and authentication were NOT RUN.

The two previous releases remained available for each role. The combined rollback restores the review worker first, then the primary and gateway.

- [Original qualification and reproduction](https://github.com/m5agent/agent-work-logs/blob/321c115096fd3404903aa214ed86d6dffbbc9311/records/m5stack-esp-emulator/2026-12-02-issue-363-btdm-rom-startup/report.md)
- [Resident evidence summary](evidence/resident.summary.json)

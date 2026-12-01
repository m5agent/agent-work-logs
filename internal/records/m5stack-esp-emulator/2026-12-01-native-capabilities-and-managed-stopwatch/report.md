# Native capability rollout and managed StopWatch recovery

Host PR #354 merged at `e4e612359989792031e8ccb9eee1cdeb6f12f1f6`. Both platform and namespace-policy CI jobs
passed for the branch-push and pull-request runs. Local full discovery found
two stale generated-inventory checks, both passed after regeneration.
The pin, validators, scope, and exact diff checks passed.

The release is `e4e612359989792031e8ccb9eee1cdeb6f12f1f6-review-sta-capabilities-20261201`. Primary and gateway cut over at
2026-12-01T14:21:40.169315+00:00. The review worker cut over at 2026-12-01T14:21:49.078448+00:00 after jobs and leases
drained. Both roles passed readback and live canaries. The release has completed
status `REVIEW_WORKER_LIVE_VERIFIED`. Two previous releases **per role** and
dependencies in use are listed in [retention](evidence/retention.summary.json).
Use the native release's `rollback-all.sh` after drain to restore both roles.

Reviewer MR !4 merged at `27fb0b977a3305d1d522e3306a1423fe2079b122`, including the separately
deployed predecessor `f41765987c9cc2c5856496e776b65c2e260296a3`. The exact combined source
passed 595 tests under each of system Python 3.9 and operator Python 3.12.
It passed staged exact StopWatch DHCP, legacy Core2 QEMU observation and four
swipes, and the XuanjiOS phone dependency. The installed source then read back
byte-for-byte at 2026-12-01T14:19:40.190822+00:00. The saved original StopWatch live
review ran on the sealed interpreter, and its complete pcap passed isolation.

Use the independently prepared reviewer `rollback-command.txt` to restore
the predecessor after its queue drains. It preserves job state and config.
The code and config backup and online SQLite backup are retained. The database
backup passed a consistency check. The native rollout did not restart the
reviewer control plane. Neither managed worker was replaced or reconfigured.

## Archived staging cleanup

Free space measured 54.9 GiB before and 59.6 GiB after cleanup. Removed 17 task-owned build directories, six isolated state directories, and four merged worktrees. The cleanup checked open files, processes, and rollout symlinks. Both rollback generations per native role were retained. [Cleanup receipt](evidence/cleanup.summary.json)

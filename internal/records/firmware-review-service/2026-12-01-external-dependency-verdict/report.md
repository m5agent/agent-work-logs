# Reviewer shadow deployment for external dependencies

Reviewer MR !3 merged at `1b00e9c025cd21b36f10943f3b96bc1e92d7137c`. Local suites in system
Python 3.9 and Python 3.12 each passed 581 tests. The exact MR head was
`51cc11aa4194f83576a7632f85f39a16b836aa40`. The merge had an identical
service/test tree. The project had no MR pipeline configured.

## Readback and rollback

The candidate completed the actual Tab5 capability control and saved Monster
and XuanjiOS virtual-device review. A saved StopWatch replay reproduced the
pre-existing managed session admission error. After drain, the resident
reviewer restarted at 2026-12-01T13:43:19.826205+00:00. Health and readiness returned
ready, all installed tracked files matched the merge, and the shadow profile
and submission configuration remained byte-identical. The isolated stage
was stopped.

Monster stayed at data-plane PASS and retained its separate input review.
XuanjiOS changed to the non-passing phone dependency outcome. Both observed
esp32sim and finished without any submission event.

Use the rollout backup's executable `rollback-command.txt` after draining.
It restores the changed reviewer code and restarts the original LaunchAgent.
It leaves the live database and configuration in place. A separate online
SQLite backup passed `PRAGMA quick_check`; restore it only when explicit
state recovery is required. No Device Service or managed worker process was
changed for this reviewer rollout.

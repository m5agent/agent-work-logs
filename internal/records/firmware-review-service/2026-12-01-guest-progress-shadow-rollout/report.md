# Guest-progress Device Service and reviewer shadow rollout

## Virtual-device qualification

Git archive supplied the emulator source with the guest-progress polling hardening. The native bootstrap verified the lock, the exact fork source commit, patch and ROM hashes, then built the two release executables. The older separately installed ADV backlight rollout was the live rollback baseline. The previous native-defaults rollout was also retained.

The isolated Device Service booted the merged CoreS3 display and Cardputer-ADV keyboard documentation firmware. Each reported three advancing guest retirement samples with no reset and produced a framebuffer and valid evidence ZIP. Cardputer-ADV accepted Fn+1 on the normal keyboard chord API. The verified board runners passed CoreS3 15/15 and Cardputer-ADV 11/11. Session leases released and the isolated listener exited. A fresh CoreS3 session on the newly deployed review Device Service repeated the guest-progress readback.

## Reviewer deployment

The reviewer candidate was merged with a merge commit and pushed to the private default branch without force. Each interpreter passed 564 tests via `python3 -m unittest discover -s tests -v`. An online SQLite backup passed its integrity check. Deployment used Git archive and rsync, and changed only the approval reuse mode setting. All submission settings stayed false. The restarted reviewer passed health and readiness with zero leases.

## Replay and rollback

The first dry-run replay was sent to the legacy retry route. That route re-used the historical card-gcalc job ID and changed its current row. The independent snapshots route creates a fresh job, but the rollout plan required stopping and rolling back after a failed step. The original attempt's evidence was preserved under its attempt history, and the original database row is in the pre-deployment backup. The live job row reflects the completed retry. Both live code installations were restored after the job and lease drained. The reviewer checkout and worker launcher matched the backups, and health and readiness passed. The remote merge commit remains in source control.

The in-place retry was manual review with E_SIM_OBSERVATION_INCOMPLETE. It used the same source and composed bytes as the previous independent replay. Both inventories were unusable. DSH attempts fell from three to two and latency from 327.50 s to 21.35 s. Reported input/output usage moved from 38,196/56,012 to 44,476/4,523. No DSH timer expired on either card-gcalc run. The new guest exposed three advancing samples, with final health still unverified. Neither run reached SIM_VERIFIED. The shadow decision was negative, and the job covered zero claims. See the [bounded job summary](evidence/replay-summary.json) for the nine failed conditions.

The full prior baseline had four usable inventories, five DSH timeouts, 324,161 input and 329,040 output tokens, zero verified final guest-health outcomes, and zero SIM_VERIFIED outcomes across 12 jobs. The stopped run supplies no comparable batch rates. The event audit from before deployment through rollback found zero submission events. The selected job did not use the Linux worker.

The candidate build directory was removed by the bootstrap. The superseded staging tree and redundant simulator copies were removed. The retained candidate and qualification evidence used about 1.11 GiB, and the reviewer backup used about 6.12 MiB. No raw evidence, credentials, local paths, or job or session identifiers are stored in this record.

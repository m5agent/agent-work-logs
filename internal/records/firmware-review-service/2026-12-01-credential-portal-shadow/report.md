# Reviewer MR !5 shadow deployment

Source head `28b3a0247ec103a8f299d059f9577f9dbc52f10e`, merged `514c76f2b3ad499c28d31351f2fb0ad0912ea528`. The merged tree matched the tested tree. The reviewer drained before cutting over at 2026-12-01 15:07:35 UTC. The live code tree and readiness passed. The previous code and configuration were copied and the SQLite backup passed its integrity check. The live configuration stayed byte-identical in shadow with all submission switches disabled. FlipHack's exact saved image was re-scored through the live API. It produced no guest or submission and left the source snapshot unchanged.

Rollback after drain uses the `rollback-command.txt` saved in the pre-deployment backup. It restores the replaced modules and restarts the reviewer, preserving the current database. Recheck readiness, shadow mode and submission switches afterwards. The backup database is available for disaster recovery.

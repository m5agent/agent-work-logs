# DNS scoring shadow deployment

MR !6 head `53e35061e8858f96554dac7fe88a435968469a5f` merged as `b6f453feafc1cdc44b1d5412f1e2ac65469d6b74`. Full code readback matched the tested tree. The reviewer drained, and the code, configuration and SQLite database were backed up. The SQLite backup passed its integrity check. Cutover at 2026-12-01T15:30:12.738288+00:00. The shadow configuration was byte-identical after restart and all submission switches remained disabled.

The installed Python scoring module reproduced the staged read-only result on the same capture, manifest, receipt and source description. The historical files were preserved and no replay job was queued.

For rollback, drain the reviewer and run `rollback-command.txt` from the pre-deployment backup. This restores the changed modules and restarts the reviewer with the current database and configuration. Recheck health, readiness and shadow mode.

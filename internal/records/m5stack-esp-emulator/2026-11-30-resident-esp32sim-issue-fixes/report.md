# Resident esp32sim issue-fix rollout

The primary and LAN gateway switched at `2026-11-30T07:29:10.799837+00:00`. The review worker
switched at `2026-11-30T07:29:35.471117+00:00` after its queue and leases drained. The cutover
reused the original state directories, arguments and authentication configuration.
The reviewer runtime map remained off. The original session and job rows matched
after deployment, and the live watcher and saved reviewer smoke passed.

The rollout retains the previous deployment and its restoration receipt.
Run the reviewer rollback command first, then the primary and gateway rollback
command. Both executable scripts check listener identity and idle state before
swapping the launcher. The deployment receipt binds their digests and the fixture
results. Physical hardware and the original pinned pronunciation path are NOT RUN.
[Deployment receipt](evidence/deployment-summary.json)

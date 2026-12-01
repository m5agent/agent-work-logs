# Integration and resident cutover

## Source and verification

The reviewer hardening and app-only boot branches entered the integration history
through two merge commits. The final revision is \`d1b296d50b491a9296310d21cd649438bef949d4\`. All four
remote refs were read back after an atomic push to the private source repository.

The reconciliation commit keeps the CardputerDict v2 SD seed, SoftAP
runtime-bound evidence, and esp32sim crash attribution from the reviewer job parity
overlay. It also preserves Tab5 panel frame matching and native I2S playback
from the playback qualification and the dedicated StopWatch binding from the
Python 3.9 compatibility stage. The three overlapping helpers retain the new
deadline-aware waits.

\`python3 -m unittest discover -s tests\` passed 481 tests with Python 3.9.6
and separately with 3.13.15. The integrated tree passed \`git diff --check\`.

## Deployment and rollback

The worker had zero active leases and the reviewer database had zero unfinished
jobs at cutover. The deployment retained pre-change file checksums, an integrity
checked SQLite backup, a permission-restricted configuration backup, and an
executable rollback command. The live database and historical jobs stayed in
place. The installer extracted the tracked service tree from the exact Git
revision and copied it without deleting local files. All four installed
boot-context checksums matched the documented sources.

The new reviewer process returned healthy and ready. Automatic publication
stayed paused and the existing manual submission capability was preserved.
The rollback procedure restores overwritten files and removes files added by
this cutover, then restarts the reviewer. It leaves live job history in place.

## Tab5 virtual-device validation

The pending firmware SHA-256 is \`22796cb81f121d286b2ec2c73134770d72c4379e32b08d24a71f7ae0491c8dfe\`. A single request explicitly
disabled submission and enabled AI claim extraction for this job. Its outcome
was \`manual_review / SIM_PARTIAL / E_SIM_MODEL_GAP\`.
The guest observation record shows
\`0.0\` seconds against a 60-second minimum,
and the checklist contains \`5\` entries.
The virtual Tab5 recorded a guest panic before readiness, ending the smoke
before the observation window. Firmware fault attribution remains unresolved.
Three DSH attempts were rejected for low claim confidence, leaving seven
fallback coverage rows and a partial inventory receipt. The DSH phase
recorded E_DSH_OUTPUT. The terminal job remained in manual review.
Session recovery completed and the readiness readback showed zero active leases.
The attempt's event stream contains 0 submission events.
The [evidence summary](evidence/deployment.summary.json) records inventory
coverage, timing, and the report digest. Credentials, service addresses,
process and job identifiers, and raw guest data are omitted.

The result applies to this exact firmware and resident virtual-device path.
Physical hardware and a broader firmware matrix were outside scope.

# Native Overpass rollout and disk cleanup

The rollout ID is `3e5d5122149da186362b557f4325e8bc2f95f9dd-overpass-xesppie-20261201`. Host [PR #353](https://github.com/m5agent/m5stack-esp-emulator/pull/353) passed both
GitHub checks and merged at `3e5d5122149da186362b557f4325e8bc2f95f9dd`. Native pin `f0c9dc2cb9f8aeaa2744c01e1dd859ab5d2937ea` supplied
the existing guest-progress API and fixed the exact Overpass image.

The Tab5 canary ran through the installed shadow-review application
with submission disabled. The first staged harness used Python 3.12
and hit a closed response socket. The resident Python 3.9 completed
the same review path. The stock startup canary reached PASS in guest
health and observation on both runtime generations. The verdict
remained manual review because the canary has no structured claim
inventory. The installed reviewer's specialized playback guard only
admits QEMU, so playback was PARTIAL even when its runtime map
selected esp32sim. This rollout changes the Device Service pin.

The first review-worker apply was rolled back because a strict catalog
comparison rejected Tab5 changing from unavailable to creatable in
the legacy QEMU catalog. The isolated package reproduced the sole
delta, and the new rollout contains the companion firmware the
previous worker bundle lacked. The successful readback allowed only
that staged difference. The reviewer canary used esp32sim.

The primary and LAN gateway drain preceded the review-worker drain. Primary
cutover UTC was `2026-12-01T12:46:28.907465+00:00`. Review-worker cutover UTC was
`2026-12-01T12:48:42.862702+00:00`. The review preflight observed
0 active review jobs and 0
active leases. All three roles served healthy catalogs. The primary and LAN
catalogs matched. Historic stopped sessions remained visible on both
Device Service instances. After the dry run, the review worker had no
active leases. The review control plane remained in shadow mode with all
submission flags disabled. The managed worker identities were preserved
through the cutovers. See the [virtual-device evidence](../../../../records/m5stack-esp-emulator/2026-12-01-overpass-tab5-xesppie-illegal-instruction/followups/2026-12-01-native-device-service-pin/report.md).

The rollback entry points in the rollout are
`rollback-primary.sh`, `rollback-review-worker.sh`, and
`rollback-all.sh`. The last calls the review rollback before the primary
rollback. The rollback generations were
`5980404495e86d6a4b1d2786cc31542f701e8ff2-adv-backlight-20261201` and `429e9a33af2cb6e45b95d4069f4a8430385299f6-final-native-defaults-20261201` for the
primary and gateway, and `48488b95cd7c5cfee1677f2f09a6acb096f98e47-reviewer-guest-progress-20261201` and
`5980404495e86d6a4b1d2786cc31542f701e8ff2-adv-backlight-20261201` for the review worker.

Data-volume free space was **52.17 GiB** at
**88% used** before the second cleanup and
**64.5 GiB** at **85% used** after.
The [cleanup summary](evidence/cleanup-summary.json) records removals and
retained dependencies. Raw receipts are retained privately.

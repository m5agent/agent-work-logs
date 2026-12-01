# Reviewer selector after a subsequent deployment

At the native rollout, the reviewer app and review-sta module matched `65b2c60feb70d2a90eb88820da67d4530f009f20` byte for byte and the exact Geoputer reviewer replay selected esp32sim. During the subsequent Harmonica investigation the reviewer control process restarted from `d1b296d50b491a9296310d21cd649438bef949d4`, a descendant. The installed entry point and selector module matched that commit. The `preferred_device_runtime` and `preferred_runtime` functions matched the earlier commit structurally.

The backing review Device Service continued on `5980404495e86d6a4b1d2786cc31542f701e8ff2`. The exact saved Geoputer job was cloned again by the current resident reviewer with submission disabled. Its original SHA-256 was `5b74ae92ecd35d3a82e416123a0ecfb35d1fecab178bead5cbd17f49a6c220c1`; the same session's merged image was `f3d79a59296b1f770f48028c132c55456f97696bdb12c39ca4a4d0fcc6ebc945`. It selected esp32sim `review-sta`, reached `SIM_PARTIAL` (`E_INTERACTION_CLAIM_PARTIAL`), and stopped. The console and crash receipt contained neither the archived interrupt watchdog nor the core-dump re-entry. The saved snapshot recorded zero submission requests.

[Readback summary](evidence/current-reviewer-summary.json)

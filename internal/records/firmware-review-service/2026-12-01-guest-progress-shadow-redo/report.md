# Guest-progress rollout redo and independent shadow reviews

The reviewer Device Service moved from `5980404495e86d6a4b1d2786cc31542f701e8ff2-adv-backlight-20261201` to `48488b95cd7c5cfee1677f2f09a6acb096f98e47-reviewer-guest-progress-20261201`. The launcher matched the prior rollout byte for byte before the rollback command was refreshed. The switch waited for zero unfinished reviews and zero active leases. A fresh CoreS3 virtual device used the original Arduino display BIN, reached running state, and returned retirement counts 20,368,372 → 103,265,197 → 146,735,585 at three successive samples. Its framebuffer was a PNG, its evidence ZIP passed CRC validation, and its lease was released. The candidate's earlier qualification covered CoreS3 15/15, Cardputer-ADV 11/11 and accepted Fn+1.

The reviewer moved from `257c1b7b1ef5f32b08dc68c109cfe3925605211e` to `fa03d91b7b86dc197f64542cadfa4b74eb7c38c5`. The private default branch pointed to the candidate. An online SQLite backup passed `PRAGMA quick_check`. Deployment verified the installed source hashes after Git archive and rsync, then restarted the reviewer. Health and readiness passed with a new listener process and zero leases. The only added config key was `approval_reuse_mode`, set to `shadow`. All three submission flags were false before and after both cutovers.

The historical card-gcalc 0.4 source remained `manual_review / SIM_PARTIAL`. The pre-retry `done / SIM_VERIFIED` row was read from the earlier pre-deployment SQLite backup. The batch created 12 new job IDs. Each request used the independent saved-snapshot route with `sourceMode=saved_snapshot`, `useAgentReview=true`, `submit=false` and a fresh idempotency key. The canonical request hash, excluding the key, matched all 12 baseline requests. The preflight verified source firmware hashes, sizes and snapshot metadata. The post-run content in eleven baseline jobs includes derived claim sources absent in their originals, with no added summary or image alt text. The comparisons used the unchanged underlying saved metadata and the same original BINs.

Each admission measured the one-minute load and ran serially. The controller never queued above a load of 12. The job-ID set grew by exactly one per admission, and the 12 source rows' `id,status,lane,passed` values matched before admission, after admission, and after completion. The audit found zero submission events and zero new agent-submit ledger records. All 12 sessions ran locally on the same esp32sim binary, stopped, and supplied a validated ZIP. Final readiness showed zero leases and no unfinished reviews.

## Batch comparison

| Metric | First batch | Redo |
| --- | ---: | ---: |
| Usable inventories | 4 | 7 |
| DSH attempts | 20 | 18 |
| DSH timeouts | 5 | 1 |
| DSH input tokens | 324,161 | 106,151 |
| DSH output tokens | 329,040 | 62,377 |
| Verified final guest health | 0 | 7 |
| SIM_VERIFIED | 0 | 0 |
| Longest saved checklist | 67 | 50 |

DSH usage is model-reported. Timed-out attempts can emit no usage. Checklist counts show the number displayed in the conclusion and the full count saved in the report. An inventory can be structurally usable while individual functional claims remain unverified.

## Per-version results

| Firmware | Seconds | Verdict / code | Usable inventory | DSH attempts (timeouts) | DSH in / out | DSH s | Guest health / advancing samples | Covered | Checklist (shown / total) | Reuse |
| --- | ---: | --- | ---: | ---: | ---: | ---: | --- | ---: | ---: | --- |
| card-gcalc 0.4 | 77.94 | `manual_review / SIM_PARTIAL` / `E_SIM_OBSERVATION_INCOMPLETE` | 31 | 1 (0) | 6,605 / 2,750 | 12.63 | NOT VERIFIED / 3 | 0 | 15 / 21 | No |
| AD Arcade v1.9 | 93.32 | `manual_review / SIM_PARTIAL` / `E_INTERACTION_INPUT_UNSUPPORTED` | No | 2 (0) | 14,291 / 5,292 | 27.31 | PASS / 3 | 0 | 11 / 11 | No |
| Bubble Level 1.1 | 75.37 | `manual_review / SIM_PARTIAL` / `E_SIM_OBSERVATION_INCOMPLETE` | No | 2 (0) | 3,919 / 1,464 | 10.78 | NOT VERIFIED / 3 | 0 | 5 / 5 | No |
| 🎣 Pixel Fishing Rod — M5StickC Plus2 1.0.1 | 64.23 | `manual_review / SIM_PARTIAL` / `E_SIM_MODEL_GAP` | No | 2 (0) | 15,377 / 11,925 | 49.47 | NOT VERIFIED / 0 | 0 | 15 / 33 | No |
| CoinM5 - World Coin Toss 1.2 | 73.18 | `manual_review / SIM_PARTIAL` / `E_CLAIM_COVERAGE_PARTIAL` | 11 | 1 (0) | 3,074 / 842 | 5.57 | PASS / 3 | 0 | 10 / 10 | No |
| Stick RPG 1.0.0 | 81.30 | `manual_review / SIM_PARTIAL` / `E_INTERACTION_CLAIM_PARTIAL` | 15 | 2 (0) | 12,053 / 2,758 | 16.44 | PASS / 3 | 0 | 11 / 11 | No |
| M5Launcher Cardputer & ADV 2.9.1 | 86.04 | `manual_review / SIM_PARTIAL` / `E_NETWORK_PARTIAL` | 13 | 1 (0) | 3,695 / 1,127 | 6.30 | PASS / 3 | 0 | 10 / 10 | No |
| Tiny Journal 2026.11.14 | 87.81 | `manual_review / SIM_PARTIAL` / `E_NETWORK_PARTIAL` | 16 | 1 (0) | 2,175 / 1,119 | 6.97 | PASS / 3 | 0 | 12 / 12 | No |
| CapLab: Sub-GHz + NFC Lab for Cardputer ADV 1.5.1 | 171.69 | `manual_review / SIM_PARTIAL` / `E_SIM_OBSERVATION_INCOMPLETE` | No | 2 (1) | 23,626 / 19,550 | 106.86 | NOT VERIFIED / 3 | 0 | 15 / 26 | No |
| Staquarium 1.0 | 69.55 | `manual_review / SIM_PARTIAL` / `E_INTERACTION_CLAIM_PARTIAL` | 8 | 1 (0) | 2,072 / 556 | 4.59 | PASS / 3 | 0 | 7 / 7 | No |
| K85OS9.0 9.0 | 137.80 | `manual_review / SIM_PARTIAL` / `E_INTERACTION_INPUT_UNSUPPORTED` | No | 2 (0) | 16,695 / 12,633 | 57.47 | PASS / 3 | 0 | 15 / 50 | No |
| Cardputer ADV Frequency and Noise Generator 1.0 | 78.25 | `manual_review / SIM_PARTIAL` / `E_SIM_OBSERVATION_INCOMPLETE` | 25 | 1 (0) | 2,569 / 2,361 | 13.30 | NOT VERIFIED / 3 | 0 | 15 / 15 | No |

## Failed approval-reuse conditions

- **card-gcalc 0.4**. `no_comparable_approved_anchor`, `review_identity_mismatch_or_unavailable`, `description_changed_or_claim_subset_unconfirmed`, `new_or_unobserved_claim_family`, `observation_60s_unconfirmed`, `crash_reset_or_guest_health_unconfirmed`, `settled_screens_changed_or_unobserved`, `network_endpoints_changed_or_unobserved`, `earlier_version_unconfirmed`.
- **AD Arcade v1.9**. `no_comparable_approved_anchor`, `review_identity_mismatch_or_unavailable`, `description_changed_or_claim_subset_unconfirmed`, `new_or_unobserved_claim_family`, `settled_screens_changed_or_unobserved`, `network_endpoints_changed_or_unobserved`, `earlier_version_unconfirmed`.
- **Bubble Level 1.1**. `no_comparable_approved_anchor`, `review_identity_mismatch_or_unavailable`, `description_changed_or_claim_subset_unconfirmed`, `new_or_unobserved_claim_family`, `observation_60s_unconfirmed`, `crash_reset_or_guest_health_unconfirmed`, `network_endpoints_changed_or_unobserved`, `earlier_version_unconfirmed`.
- **🎣 Pixel Fishing Rod — M5StickC Plus2 1.0.1**. `no_comparable_approved_anchor`, `review_identity_mismatch_or_unavailable`, `description_changed_or_claim_subset_unconfirmed`, `new_or_unobserved_claim_family`, `guest_not_ready`, `observation_60s_unconfirmed`, `crash_reset_or_guest_health_unconfirmed`, `settled_screens_changed_or_unobserved`, `network_endpoints_changed_or_unobserved`, `earlier_version_unconfirmed`.
- **CoinM5 - World Coin Toss 1.2**. `no_comparable_approved_anchor`, `review_identity_mismatch_or_unavailable`, `description_changed_or_claim_subset_unconfirmed`, `new_or_unobserved_claim_family`, `settled_screens_changed_or_unobserved`, `network_endpoints_changed_or_unobserved`, `earlier_version_unconfirmed`.
- **Stick RPG 1.0.0**. `no_comparable_approved_anchor`, `review_identity_mismatch_or_unavailable`, `description_changed_or_claim_subset_unconfirmed`, `new_or_unobserved_claim_family`, `settled_screens_changed_or_unobserved`, `network_endpoints_changed_or_unobserved`, `earlier_version_unconfirmed`.
- **M5Launcher Cardputer & ADV 2.9.1**. `no_comparable_approved_anchor`, `review_identity_mismatch_or_unavailable`, `description_changed_or_claim_subset_unconfirmed`, `new_or_unobserved_claim_family`, `settled_screens_changed_or_unobserved`, `network_endpoints_changed_or_unobserved`, `earlier_version_unconfirmed`.
- **Tiny Journal 2026.11.14**. `no_comparable_approved_anchor`, `review_identity_mismatch_or_unavailable`, `description_changed_or_claim_subset_unconfirmed`, `new_or_unobserved_claim_family`, `settled_screens_changed_or_unobserved`, `network_endpoints_changed_or_unobserved`, `earlier_version_unconfirmed`.
- **CapLab: Sub-GHz + NFC Lab for Cardputer ADV 1.5.1**. `no_comparable_approved_anchor`, `review_identity_mismatch_or_unavailable`, `description_changed_or_claim_subset_unconfirmed`, `new_or_unobserved_claim_family`, `observation_60s_unconfirmed`, `crash_reset_or_guest_health_unconfirmed`, `settled_screens_changed_or_unobserved`, `network_endpoints_changed_or_unobserved`, `earlier_version_unconfirmed`.
- **Staquarium 1.0**. `no_comparable_approved_anchor`, `review_identity_mismatch_or_unavailable`, `description_changed_or_claim_subset_unconfirmed`, `new_or_unobserved_claim_family`, `settled_screens_changed_or_unobserved`, `network_endpoints_changed_or_unobserved`, `earlier_version_unconfirmed`.
- **K85OS9.0 9.0**. `no_comparable_approved_anchor`, `review_identity_mismatch_or_unavailable`, `description_changed_or_claim_subset_unconfirmed`, `new_or_unobserved_claim_family`, `settled_screens_changed_or_unobserved`, `network_endpoints_changed_or_unobserved`, `security_results_worse_or_unobserved`, `earlier_version_unconfirmed`.
- **Cardputer ADV Frequency and Noise Generator 1.0**. `no_comparable_approved_anchor`, `review_identity_mismatch_or_unavailable`, `description_changed_or_claim_subset_unconfirmed`, `new_or_unobserved_claim_family`, `observation_60s_unconfirmed`, `crash_reset_or_guest_health_unconfirmed`, `settled_screens_changed_or_unobserved`, `network_endpoints_changed_or_unobserved`, `earlier_version_unconfirmed`.

## Guest health

The reviewer copies the board catalog feature map at `service/app.py:2348`. The Device Service catalog derives that map from the default runtime at `platform/tools/device_service.py:13131` and `:13211–13212`. The live catalog readback showed QEMU as the default for the affected boards. Its device-state flag propagated into the plan, while the actual esp32sim session reported `device_state_supported=false`. The running-session endpoint enforces the selected backend's actual capability at `platform/tools/device_service.py:12276–12287` and returns 409 via `:11967–11968`.

The final reviewer receives three progress samples and builds the progress receipt at `service/app.py:5603–5610`. The independent receipt requires sustained core-0 retirement and stable reset state at `service/guest_evidence.py:131–144`. The reviewer then calls the optional device-state endpoint at `service/app.py:5611–5614` when the catalog advertises it. The same-session Device Service request log and `observation.json` confirm the 409. The exception handler at `service/app.py:5643–5647` overwrites final health with `final_guest_health_incomplete` and changes the observation to `PARTIAL`, while retaining the three valid samples. This also reproduces the historical card-gcalc diagnosis.

- card-gcalc 0.4. Core 0 retired counts 18,013,898 → 18,076,207 → 18,142,176. Device-state HTTP 409 responses 2.
- Bubble Level 1.1. Core 0 retired counts 105,759,528 → 107,545,848 → 109,364,576. Device-state HTTP 409 responses 2.
- CapLab: Sub-GHz + NFC Lab for Cardputer ADV 1.5.1. Core 0 retired counts 113,656,306 → 115,638,108 → 117,586,450. Device-state HTTP 409 responses 2.
- Cardputer ADV Frequency and Noise Generator 1.0. Core 0 retired counts 58,472,305 → 59,361,853 → 60,212,725. Device-state HTTP 409 responses 2.

## Rollback and validation scope

The rollback command for the Device Service and the reviewer rollback from the new backup were retained. This redo did not execute either rollback. Source code and the published M5Burner states were left alone. Validation used the native virtual-device lane. Physical hardware and browser WASM were NOT RUN because the deployed path was the native reviewer service.

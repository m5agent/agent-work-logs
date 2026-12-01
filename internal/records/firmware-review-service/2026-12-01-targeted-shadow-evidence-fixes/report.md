# Targeted shadow reviewer validation

GitLab main advanced from `fa03d91b7b86dc197f64542cadfa4b74eb7c38c5` to merge commit `ed1e00cbdf0d5cf7c1b83aa48c765a921e25e6e7` by a regular push. The full unittest suite passed 572 tests on Python 3.9.6 and 3.13.15.

The deployment used a private tracked-service and configuration backup and SQLite online backup with a successful integrity check. Git archive and rsync installed the tracked service files. The new process passed health and readiness. Shadow mode was already configured. The deployment added zero config keys and left all three submission flags false. Rollback was not invoked.

The shadow batch admitted 7 fresh saved-snapshot jobs, serially. Each used the previous request shape and the same verified original BIN. Before each admission the one-minute load was at most 12. All 24 source and comparison database rows remained byte-equivalent by full-row digest. Each admission and completion added exactly one job ID to the pre-run inventory. Zero submission events and zero new agent-submission ledger rows were observed. Final active leases were zero.

Guest health moved from 3/7 to 7/7, with 4/4 of the previously affected jobs passing. Usable inventories moved from 3/7 to 7/7, including 4/4 of the four previously missing inventories. Approval reuse reported only `no_anchor` for 7/7. The previous batch had 13 settled-screen fingerprints and the current batch has 0. The current run recorded 0 fingerprints for 0 confirmed inputs. `SIM_VERIFIED` moved from 0 to 0.

DSH token counts are model-reported input and output counts. A timeout can finish without reporting usage. Checklist sizes show the displayed cap and the full report count. A usable inventory establishes that the structured response validated. A covered claim requires a passing claim-specific check.

## New jobs

| Firmware | New job | Seconds | Verdict and code | Usable inventory (claims) | Attempts | Input / output model tokens | DSH s | Guest health | Covered | Checklist shown / total | Fingerprints / confirmed inputs |
| --- | --- | ---: | --- | ---: | ---: | ---: | ---: | --- | ---: | ---: | ---: |
| card-gcalc 0.4 | `job-752125d82fe6` | 73.33 | `manual_review / SIM_PARTIAL` `E_INTERACTION_CLAIM_PARTIAL` | yes 25 | 1 | 12,101 / 1,328 | 8.12 | PASS | 0 | 15 / 24 | 0 / 0 |
| Bubble Level 1.1 | `job-504c2332de97` | 69.32 | `manual_review / SIM_PARTIAL` `E_CLAIM_COVERAGE_PARTIAL` | yes 10 | 1 | 3,581 / 554 | 4.62 | PASS | 0 | 6 / 6 | 0 / 0 |
| CapLab 1.5.1 | `job-872d7645780e` | 92.40 | `manual_review / SIM_PARTIAL` `E_INTERACTION_CLAIM_PARTIAL` | yes 58 | 1 | 4,042 / 3,089 | 13.26 | PASS | 0 | 15 / 59 | 0 / 0 |
| ADV Frequency and Noise Generator 1.0 | `job-51846681fbb7` | 72.62 | `manual_review / SIM_PARTIAL` `E_INTERACTION_CLAIM_PARTIAL` | yes 31 | 1 | 3,131 / 1,624 | 7.83 | PASS | 0 | 15 / 16 | 0 / 0 |
| CoinM5 1.2 | `job-0634714e3248` | 71.60 | `manual_review / SIM_PARTIAL` `E_CLAIM_COVERAGE_PARTIAL` | yes 11 | 1 | 2,902 / 597 | 5.23 | PASS | 0 | 10 / 10 | 0 / 0 |
| AD Arcade v1.9 | `job-c7aa9641e541` | 72.02 | `manual_review / SIM_PARTIAL` `E_INTERACTION_CLAIM_PARTIAL` | yes 33 | 1 | 3,883 / 1,520 | 7.14 | PASS | 0 | 15 / 19 | 0 / 0 |
| K85OS 9.0 | `job-f78ed97854c7` | 100.07 | `manual_review / SIM_PARTIAL` `E_NETWORK_PARTIAL` | yes 44 | 2 | 6,292 / 4,485 | 20.56 | PASS | 0 | 15 / 83 | 0 / 0 |

## Previous jobs

| Firmware | Previous job | Seconds | Verdict and code | Usable inventory (claims) | Attempts | Input / output model tokens | DSH s | Guest health | Covered | Checklist shown / total | Fingerprints / confirmed inputs |
| --- | --- | ---: | --- | ---: | ---: | ---: | ---: | --- | ---: | ---: | ---: |
| card-gcalc 0.4 | `job-fdc91dfc1afb` | 77.94 | `manual_review / SIM_PARTIAL` `E_SIM_OBSERVATION_INCOMPLETE` | yes 31 | 1 | 6,605 / 2,750 | 12.63 | NOT VERIFIED | 0 | 15 / 21 | 0 / 0 |
| Bubble Level 1.1 | `job-10b21549f646` | 75.37 | `manual_review / SIM_PARTIAL` `E_SIM_OBSERVATION_INCOMPLETE` | no | 2 | 3,919 / 1,464 | 10.78 | NOT VERIFIED | 0 | 5 / 5 | 6 / 6 |
| CapLab 1.5.1 | `job-96cbafcbdde3` | 171.69 | `manual_review / SIM_PARTIAL` `E_SIM_OBSERVATION_INCOMPLETE` | no | 2 | 23,626 / 19,550 | 106.86 | NOT VERIFIED | 0 | 15 / 26 | 4 / 10 |
| ADV Frequency and Noise Generator 1.0 | `job-5288fd28be55` | 78.25 | `manual_review / SIM_PARTIAL` `E_SIM_OBSERVATION_INCOMPLETE` | yes 25 | 1 | 2,569 / 2,361 | 13.30 | NOT VERIFIED | 0 | 15 / 15 | 0 / 0 |
| CoinM5 1.2 | `job-627d394b272c` | 73.18 | `manual_review / SIM_PARTIAL` `E_CLAIM_COVERAGE_PARTIAL` | yes 11 | 1 | 3,074 / 842 | 5.57 | PASS | 0 | 10 / 10 | 0 / 0 |
| AD Arcade v1.9 | `job-57cb9ec5e0ee` | 93.32 | `manual_review / SIM_PARTIAL` `E_INTERACTION_INPUT_UNSUPPORTED` | no | 2 | 14,291 / 5,292 | 27.31 | PASS | 0 | 11 / 11 | 0 / 4 |
| K85OS 9.0 | `job-cae4ed0e4271` | 137.80 | `manual_review / SIM_PARTIAL` `E_INTERACTION_INPUT_UNSUPPORTED` | no | 2 | 16,695 / 12,633 | 57.47 | PASS | 0 | 15 / 50 | 3 / 8 |

## Claim, input and reuse evidence

### card-gcalc 0.4

- Uncovered claim rows by reason, previous. claim_confidence_below_threshold ×11, context_requires_independent_review ×6, functional_term_not_covered ×6, no_claim_specific_simulator_oracle ×11, source_span_not_classified ×4, unsupported_script_requires_independent_review ×3.
- Uncovered claim rows by reason, current. claim_confidence_below_threshold ×10, context_requires_independent_review ×3, functional_term_not_covered ×7, no_claim_specific_simulator_oracle ×9, source_span_not_classified ×12, unsupported_script_requires_independent_review ×3.
- Covered claims. None.
- Approval reuse, previous. no candidate (no_comparable_approved_anchor, review_identity_mismatch_or_unavailable, description_changed_or_claim_subset_unconfirmed, new_or_unobserved_claim_family, observation_60s_unconfirmed, crash_reset_or_guest_health_unconfirmed, settled_screens_changed_or_unobserved, network_endpoints_changed_or_unobserved, earlier_version_unconfirmed).
- Approval reuse, current. no candidate (no_anchor).
- Guest health, current. runtime_guest_progress_sustained. Core 0 retired counts [18810127, 18872427, 18934736].
- Same-session archive validation PASS and recorded stop state `stopped`.
- Screen evidence, previous. No device input was recorded.
- Screen evidence, current. No device input was recorded.
- The audit resolved 25 numbered references back to exact original source spans.
- DSH attempt results, current. accepted.

### Bubble Level 1.1

- Uncovered claim rows by reason, previous. category_requires_a_required_function_claim ×1, functional_term_not_covered ×3, structured_claim_inventory_missing ×1.
- Uncovered claim rows by reason, current. claim_confidence_below_threshold ×1, context_requires_independent_review ×1, functional_term_not_covered ×1, no_claim_specific_simulator_oracle ×4.
- Covered claims. None.
- Approval reuse, previous. no candidate (no_comparable_approved_anchor, review_identity_mismatch_or_unavailable, description_changed_or_claim_subset_unconfirmed, new_or_unobserved_claim_family, observation_60s_unconfirmed, crash_reset_or_guest_health_unconfirmed, network_endpoints_changed_or_unobserved, earlier_version_unconfirmed).
- Approval reuse, current. no candidate (no_anchor).
- Guest health, current. runtime_guest_progress_sustained. Core 0 retired counts [105629896, 107481032, 109299760].
- Same-session archive validation PASS and recorded stop state `stopped`.
- Input 1, previous. `motion/edge` confirmed, frame pair saved, fingerprint present.
- Input 2, previous. `motion/edge` confirmed, frame pair saved, fingerprint present.
- Input 3, previous. `motion/flat` confirmed, frame pair saved, fingerprint present.
- Input 4, previous. `motion/flat` confirmed, frame pair saved, fingerprint present.
- Input 5, previous. `motion/edge` confirmed, frame pair saved, fingerprint present.
- Input 6, previous. `motion/flat` confirmed, frame pair saved, fingerprint present.
- Screen evidence, current. No device input was recorded.
- The audit resolved 10 numbered references back to exact original source spans.
- DSH attempt results, current. accepted.

### CapLab 1.5.1

- Uncovered claim rows by reason, previous. category_requires_a_required_function_claim ×1, functional_term_not_covered ×32, structured_claim_inventory_missing ×1.
- Uncovered claim rows by reason, current. category_requires_a_required_function_claim ×1, claim_confidence_below_threshold ×35, context_requires_independent_review ×7, functional_term_not_covered ×23, no_claim_specific_simulator_oracle ×15, source_span_not_classified ×27.
- Covered claims. None.
- Approval reuse, previous. no candidate (no_comparable_approved_anchor, review_identity_mismatch_or_unavailable, description_changed_or_claim_subset_unconfirmed, new_or_unobserved_claim_family, observation_60s_unconfirmed, crash_reset_or_guest_health_unconfirmed, settled_screens_changed_or_unobserved, network_endpoints_changed_or_unobserved, earlier_version_unconfirmed).
- Approval reuse, current. no candidate (no_anchor).
- Guest health, current. runtime_guest_progress_sustained. Core 0 retired counts [137600510, 139549176, 141430643].
- Same-session archive validation PASS and recorded stop state `stopped`.
- Input 1, previous. `interaction/key_g` confirmed, frame pair absent, fingerprint absent.
- Input 2, previous. `recovery/key_g` confirmed, frame pair saved, fingerprint present.
- Input 3, previous. `recovery/key_g` confirmed, frame pair saved, fingerprint present.
- Input 4, previous. `interaction/key_h` confirmed, frame pair absent, fingerprint absent.
- Input 5, previous. `recovery/key_h` confirmed, frame pair saved, fingerprint present.
- Input 6, previous. `recovery/key_h` confirmed, frame pair saved, fingerprint present.
- Input 7, previous. `interaction/key_ret` confirmed, frame pair absent, fingerprint absent.
- Input 8, previous. `interaction/key_spc` confirmed, frame pair absent, fingerprint absent.
- Input 9, previous. `interaction/key_a` confirmed, frame pair absent, fingerprint absent.
- Input 10, previous. `interaction/hold_a` confirmed, frame pair absent, fingerprint absent.
- Screen evidence, current. No device input was recorded.
- The runtime profile changed from default to review-sta with the same runtime binary and device.
- The audit resolved 58 numbered references back to exact original source spans.
- DSH attempt results, current. accepted.

### ADV Frequency and Noise Generator 1.0

- Uncovered claim rows by reason, previous. claim_confidence_below_threshold ×4, claim_span_category_mismatch ×6, context_requires_independent_review ×3, functional_term_not_covered ×1, input_control_unmapped ×2, no_claim_specific_simulator_oracle ×8.
- Uncovered claim rows by reason, current. claim_confidence_below_threshold ×10, claim_span_category_mismatch ×8, context_requires_independent_review ×3, functional_term_not_covered ×2, input_control_unmapped ×1, no_claim_specific_simulator_oracle ×7, source_span_not_classified ×2.
- Covered claims. None.
- Approval reuse, previous. no candidate (no_comparable_approved_anchor, review_identity_mismatch_or_unavailable, description_changed_or_claim_subset_unconfirmed, new_or_unobserved_claim_family, observation_60s_unconfirmed, crash_reset_or_guest_health_unconfirmed, settled_screens_changed_or_unobserved, network_endpoints_changed_or_unobserved, earlier_version_unconfirmed).
- Approval reuse, current. no candidate (no_anchor).
- Guest health, current. runtime_guest_progress_sustained. Core 0 retired counts [69649913, 70887545, 72047825].
- Same-session archive validation PASS and recorded stop state `stopped`.
- Screen evidence, previous. No device input was recorded.
- Screen evidence, current. No device input was recorded.
- The audit resolved 31 numbered references back to exact original source spans.
- DSH attempt results, current. accepted.

### CoinM5 1.2

- Uncovered claim rows by reason, previous. claim_confidence_below_threshold ×4, context_requires_independent_review ×5, source_span_not_classified ×3, unknown_category_needs_review ×1.
- Uncovered claim rows by reason, current. claim_confidence_below_threshold ×4, context_requires_independent_review ×6, source_span_not_classified ×3, unknown_category_needs_review ×1.
- Covered claims. None.
- Approval reuse, previous. no candidate (no_comparable_approved_anchor, review_identity_mismatch_or_unavailable, description_changed_or_claim_subset_unconfirmed, new_or_unobserved_claim_family, settled_screens_changed_or_unobserved, network_endpoints_changed_or_unobserved, earlier_version_unconfirmed).
- Approval reuse, current. no candidate (no_anchor).
- Guest health, current. runtime_guest_progress_sustained. Core 0 retired counts [2999682797, 3058685578, 3121597312].
- Same-session archive validation PASS and recorded stop state `stopped`.
- Screen evidence, previous. No device input was recorded.
- Screen evidence, current. No device input was recorded.
- The audit resolved 11 numbered references back to exact original source spans.
- DSH attempt results, current. accepted.

### AD Arcade v1.9

- Uncovered claim rows by reason, previous. category_requires_a_required_function_claim ×2, declared_hold_duration_not_covered ×1, functional_term_not_covered ×16, structured_claim_inventory_missing ×1, unknown_category_needs_review ×1.
- Uncovered claim rows by reason, current. category_requires_a_required_function_claim ×1, claim_confidence_below_threshold ×15, context_requires_independent_review ×9, functional_term_not_covered ×12, no_claim_specific_simulator_oracle ×7, source_span_not_classified ×3, unknown_category_needs_review ×1.
- Covered claims. None.
- Approval reuse, previous. no candidate (no_comparable_approved_anchor, review_identity_mismatch_or_unavailable, description_changed_or_claim_subset_unconfirmed, new_or_unobserved_claim_family, settled_screens_changed_or_unobserved, network_endpoints_changed_or_unobserved, earlier_version_unconfirmed).
- Approval reuse, current. no candidate (no_anchor).
- Guest health, current. runtime_guest_progress_sustained. Core 0 retired counts [107195750, 109042111, 110761812].
- Same-session archive validation PASS and recorded stop state `stopped`.
- Input 1, previous. `interaction/key_up` unconfirmed, frame pair absent, fingerprint absent.
- Input 2, previous. `interaction/key_a` confirmed, frame pair absent, fingerprint absent.
- Input 3, previous. `recovery/key_a` confirmed, frame pair saved, fingerprint absent.
- Input 4, previous. `interaction/key_b` confirmed, frame pair absent, fingerprint absent.
- Input 5, previous. `recovery/key_b` confirmed, frame pair saved, fingerprint absent.
- Screen evidence, current. No device input was recorded.
- The audit resolved 33 numbered references back to exact original source spans.
- DSH attempt results, current. accepted.

### K85OS 9.0

- Uncovered claim rows by reason, previous. category_requires_a_required_function_claim ×2, declared_hold_duration_not_covered ×4, functional_term_not_covered ×106, network_display_requires_fixture_frame ×2, structured_claim_inventory_missing ×1, unknown_category_needs_review ×1.
- Uncovered claim rows by reason, current. category_requires_a_required_function_claim ×2, claim_confidence_below_threshold ×34, claim_span_category_mismatch ×2, context_requires_independent_review ×2, declared_hold_duration_not_covered ×4, functional_term_not_covered ×105, network_display_requires_fixture_frame ×2, source_span_not_classified ×40, unknown_category_needs_review ×1.
- Covered claims. None.
- Approval reuse, previous. no candidate (no_comparable_approved_anchor, review_identity_mismatch_or_unavailable, description_changed_or_claim_subset_unconfirmed, new_or_unobserved_claim_family, settled_screens_changed_or_unobserved, network_endpoints_changed_or_unobserved, security_results_worse_or_unobserved, earlier_version_unconfirmed).
- Approval reuse, current. no candidate (no_anchor).
- Guest health, current. runtime_guest_progress_sustained. Core 0 retired counts [796941550, 802036459, 806543176].
- Same-session archive validation PASS and recorded stop state `stopped`.
- Input 1, previous. `interaction/key_a` confirmed, frame pair absent, fingerprint absent.
- Input 2, previous. `recovery/key_a` confirmed, frame pair saved, fingerprint present.
- Input 3, previous. `recovery/key_a` confirmed, frame pair saved, fingerprint present.
- Input 4, previous. `interaction/key_b` confirmed, frame pair absent, fingerprint absent.
- Input 5, previous. `recovery/key_b` confirmed, frame pair saved, fingerprint present.
- Input 6, previous. `recovery/key_b` confirmed, frame pair saved, fingerprint absent.
- Input 7, previous. `interaction/chord_a_b` unconfirmed, frame pair absent, fingerprint absent.
- Input 8, previous. `interaction/hold_a` confirmed, frame pair absent, fingerprint absent.
- Input 9, previous. `interaction/hold_b` confirmed, frame pair absent, fingerprint absent.
- Screen evidence, current. No device input was recorded.
- The audit resolved 44 numbered references back to exact original source spans.
- DSH attempt results, current. E_DSH_OUTPUT, accepted.

Screen capture after a live confirmed input was NOT RUN in this batch. With a usable structured inventory and no explicit interaction override, the reviewer leaves exploratory inputs out of the plan and runs only independently admitted claim probes. No input of either kind was recorded for these jobs. The existing unit test for the generic shadow input pair passed on both Python interpreters.

## Validation scope

The run exercised the deployed reviewer with native esp32sim virtual devices. The summary binds each job to the source BIN, composed Flash, board, profile, runtime binary, session digest and evidence archive SHA-256. The audit checked ZIP members against their manifest hashes and checked stored screen fingerprints against decoded images where frame pairs were available.

Physical hardware and browser WASM were NOT RUN. The batch tested saved-snapshot review through the live reviewer. The virtual device evidence establishes only the runtime paths observed in those sessions.

[Machine-readable evidence](evidence/targeted-shadow-summary.json).

# Claim inventory and reviewer checklist shadow validation

GitLab main advanced by a regular push from `1b00e9c025cd21b36f10943f3b96bc1e92d7137c` to `f41765987c9cc2c5856496e776b65c2e260296a3`. The second parent was `aa7d3eeb7d7866c50036b58b0a2723241d2f8e76`. The integration used `git merge --no-ff` and passed `git diff --check`. The full `python -m unittest discover -s tests -v` suite passed 593 cases on each of Python 3.9.6 and 3.13.15.

Before the drained cutover, the tracked files matched the installed GitLab main. The backup included the tracked service tree, configuration, a SQLite online backup, and a rollback script. The SQLite quick check passed. Deployment used a Git archive and rsync, added no configuration keys, then restarted with launchd. The replacement process passed health and readiness with zero active leases. Shadow mode and all three disabled submission flags verified on readback. The backup remains available and rollback was unused.

## Virtual-device validation

The reviewer ran seven fresh saved-snapshot jobs through its normal API. Each request used `sourceMode=saved_snapshot`, `useAgentReview=true` and `submit=false`. The admission tool checked one-minute load against 12 before each new job and used a new idempotency key for each admission. Firmware hashes and the prior request SHA matched. The 38 protected historical rows remained unchanged.

Fresh job `job-957da4fcc366` passed the immediate admission count and had 1 overlapping admission on the shared service (`job-4d564277d563`) by the terminal snapshot. Its service-wide terminal job-count check failed. Its saved snapshot clone and 38 protected rows verified.
Fresh job `job-cc2289578cce` passed the immediate admission count and had 1 overlapping admission on the shared service (`job-3b981b0abc1f`) by the terminal snapshot. Its service-wide terminal job-count check failed. Its saved snapshot clone and 38 protected rows verified.

The first four jobs ran on `f41765987c9cc2c5856496e776b65c2e260296a3`. A separately deployed StopWatch binding merged into GitLab main and restarted the service after the frequency generator job completed. The terminal-time database count for the frequency generator was reconstructed from creation and completion timestamps. One unrelated job arrived after that firmware finished. The remaining three tests ran on descendant `27fb0b977a3305d1d522e3306a1423fe2079b122` with the same reviewer configuration and the same claim and checklist implementation. The rollout interruption means the seven jobs span two reviewer builds.

The batch wrote zero submission events and zero new agent-submission ledger rows. It ended with zero reviewer leases.

| Firmware | Fresh job | Seconds | Verdict and code | Usable claims (prior → new) | Guest health / app liveness | Checklist shown / total | Linked screen diagnostics | Contradictions |
| --- | --- | ---: | --- | ---: | --- | ---: | --- | ---: |
| card-gcalc 0.4 | `job-dd801462dd93` | 82.32 | `SIM_PARTIAL` / `E_CLAIM_COVERAGE_PARTIAL` | 27 → 25 | PASS / PASS (fresh_frame_source_responded) | 15 / 21 | None | 0 |
| Bubble Level 1.1 | `job-957da4fcc366` | 78.68 | `SIM_PARTIAL` / `E_CLAIM_COVERAGE_PARTIAL` | 12 → 10 | PASS / PASS (fresh_frame_source_responded) | 2 / 2 | None | 0 |
| CapLab 1.5.1 | `job-3905c3307f32` | 120.36 | `SIM_PARTIAL` / `E_NETWORK_PARTIAL` | 39 → 57 | PASS / PASS (fresh_frame_source_responded) | 15 / 55 | None | 0 |
| ADV Frequency and Noise Generator 1.0 | `job-5d76561ed39e` | 96.10 | `SIM_PARTIAL` / `E_CLAIM_COVERAGE_PARTIAL` | 31 → 26 | PASS / PASS (fresh_frame_source_responded) | 15 / 17 | None | 0 |
| CoinM5 1.2 | `job-cc2289578cce` | 85.27 | `SIM_PARTIAL` / `E_CLAIM_COVERAGE_PARTIAL` | 11 → 11 | PASS / PASS (fresh_frame_source_responded) | 10 / 10 | None | 0 |
| AD Arcade v1.9 | `job-b61c20bb7688` | 77.66 | `SIM_PARTIAL` / `E_CLAIM_COVERAGE_PARTIAL` | 39 → 9 | PASS / PASS (fresh_frame_source_responded) | 15 / 20 | None | 0 |
| K85OS 9.0 | `job-656fcbfcba5f` | 119.99 | `SIM_PARTIAL` / `E_INTERACTION_INPUT_UNSUPPORTED` | 0 (unusable) → 0 (unusable) | PASS / PASS (fresh_frame_source_responded) | 15 / 50 | None | 0 |

The native runtime identity matched in 7/7 comparisons. Changed or unavailable identity: none. DSH extraction can also vary between jobs. Treat the counts as a comparison of observed batches.

Covered claims 0. Checklist credit entries 0. Approval reuse in firmware order: card-gcalc False (no_anchor); Bubble Level False (no_anchor); CapLab: Sub-GHz + NFC Lab for Cardputer ADV False (no_anchor); Cardputer ADV Frequency and Noise Generator False (no_anchor); CoinM5 - World Coin Toss False (no_anchor); AD Arcade False (no_anchor); K85OS9.0 False (no_anchor).

## Required unresolved rows

The [previous report](../2026-12-01-exploratory-input-shadow/report.md) identifies the exact comparison jobs and inventory counts. The before-and-after reason counts come from those jobs' retained claim-coverage rows. Optional unresolved rows are available separately in the evidence summary.

| Reason | Prior | New | Delta |
| --- | ---: | ---: | ---: |
| `category_requires_a_required_function_claim` | 3 | 4 | +1 |
| `claim_confidence_below_threshold` | 39 | 77 | +38 |
| `claim_span_category_mismatch` | 9 | 9 | +0 |
| `context_requires_independent_review` | 30 | 20 | -10 |
| `declared_hold_duration_not_covered` | 4 | 5 | +1 |
| `functional_term_not_covered` | 139 | 160 | +21 |
| `network_display_requires_fixture_frame` | 2 | 2 | +0 |
| `no_claim_specific_simulator_oracle` | 65 | 17 | -48 |
| `optionality_not_explicit_in_span` | 1 | 0 | -1 |
| `source_span_not_classified` | 41 | 74 | +33 |
| `structured_claim_inventory_missing` | 1 | 1 | +0 |
| `unknown_category_needs_review` | 3 | 3 | +0 |
| `unsupported_script_requires_independent_review` | 3 | 3 | +0 |
| **Total** | **340** | **375** | **+35** |

- **card-gcalc 0.4 (36 → 51)**. `claim_confidence_below_threshold` 5→19, `context_requires_independent_review` 6→3, `functional_term_not_covered` 3→9, `no_claim_specific_simulator_oracle` 13→0, `source_span_not_classified` 6→17, `unsupported_script_requires_independent_review` 3→3.
- **Bubble Level 1.1 (8 → 5)**. `claim_confidence_below_threshold` 1→1, `context_requires_independent_review` 0→1, `functional_term_not_covered` 1→0, `no_claim_specific_simulator_oracle` 6→3.
- **CapLab 1.5.1 (82 → 116)**. `category_requires_a_required_function_claim` 1→1, `claim_confidence_below_threshold` 13→41, `context_requires_independent_review` 5→3, `functional_term_not_covered` 19→25, `no_claim_specific_simulator_oracle` 18→10, `source_span_not_classified` 26→36.
- **ADV Frequency and Noise Generator 1.0 (40 → 38)**. `claim_confidence_below_threshold` 14→9, `claim_span_category_mismatch` 9→9, `context_requires_independent_review` 2→5, `functional_term_not_covered` 4→7, `no_claim_specific_simulator_oracle` 5→1, `source_span_not_classified` 6→7.
- **CoinM5 1.2 (12 → 16)**. `claim_confidence_below_threshold` 2→6, `context_requires_independent_review` 6→4, `no_claim_specific_simulator_oracle` 2→0, `source_span_not_classified` 1→5, `unknown_category_needs_review` 1→1.
- **AD Arcade v1.9 (46 → 33)**. `category_requires_a_required_function_claim` 0→1, `claim_confidence_below_threshold` 4→1, `context_requires_independent_review` 11→4, `declared_hold_duration_not_covered` 0→1, `functional_term_not_covered` 6→13, `no_claim_specific_simulator_oracle` 21→3, `optionality_not_explicit_in_span` 1→0, `source_span_not_classified` 2→9, `unknown_category_needs_review` 1→1.
- **K85OS 9.0 (116 → 116)**. `category_requires_a_required_function_claim` 2→2, `declared_hold_duration_not_covered` 4→4, `functional_term_not_covered` 106→106, `network_display_requires_fixture_frame` 2→2, `structured_claim_inventory_missing` 1→1, `unknown_category_needs_review` 1→1.

## Checklist review

I read each checklist below in full, including entries beyond the 15 shown in the job conclusion.

- **card-gcalc 0.4 (21 entries)**. Good for finding a concrete arithmetic test, slow for an approval decision. “1/3+1/6 gives 1/2” gives a precise expected result. The associated instruction asks for an input and any state change. The reviewer still needs the exact key sequence and output evidence for that result. The list mixes arithmetic, Python, display and peripheral checks with headings and coverage flags, and the conclusion hides six of the 21 entries behind the report.
- **Bubble Level 1.1 (2 entries)**. Fast to identify the work. “Lay it flat and it works as a bullseye level” and “Stand it on its long edge and it switches to a tubular level” give an actionable two-pose test. The motion input was accepted and the frame changed. The checklist needs labeled flat and edge frames, tilt direction checks, and confirmation of the automatic transition without button input before an approval decision. The separate item for the title adds no test.
- **CoinM5 1.2 (10 entries)**. Slow for an approval decision. “appropriately random answer” and “total 176 coins” are visible, but the checklist supplies no toss control, no examples of both outcomes and no way to verify the coin count. It assigns a storage readback to the coin count without identifying a file or inventory. The duplicated English and Japanese text, disclaimer and divider add manual rows without adding tests.

Physical hardware and browser WASM were NOT RUN. The [evidence summary](evidence/comparison-summary.json) binds firmware and native runtime digests to inputs, observations, stop state and archive results.

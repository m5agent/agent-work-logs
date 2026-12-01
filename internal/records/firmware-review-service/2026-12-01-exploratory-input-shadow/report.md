# Exploratory-input shadow deployment

GitLab main advanced by a regular push to merge commit `c495e3948a6e208b5fdf75880a6155ce0ee73f74` from `ed1e00cbdf0d5cf7c1b83aa48c765a921e25e6e7`. The second parent is `a782330b988321927402f137234ff96b1340bf28`. `/usr/bin/python3` 3.9.6 and Python 3.13.15 each passed all 577 unittest cases.

The replacement reviewer passed health and readiness after a drained restart. Deployment backed up the tracked service tree, the configuration and SQLite via `.backup`, then installed the tracked files with Git archive and rsync. No config keys were added. All submission settings stayed disabled and approval reuse stayed in shadow mode. The rollback command was retained and remains unused.

The batch used seven serial saved-snapshot admissions with agent review enabled and submission disabled. Each before/after check found one new job and the same 31 historical rows. The ledger and event readbacks recorded 0 new agent submissions and 0 submission event types. Final active leases were 0.

The seven fresh virtual-device reviews recorded 24 exploratory request attempts, 23 accepted exploratory inputs, 18 screen changes, and 26 settled-screen fingerprints across all input paths. K85OS rejected both DSH outputs with `E_DSH_OUTPUT` and used the legacy probe plan, which supplied eight accepted input events and eight of the fingerprints. The immediate previous batch had zero review input receipts and fingerprints. Its four CapLab network setup inputs are outside that count, as are the four in the current CapLab session. The earlier run had 28 accepted receipts and 13 fingerprints in the persistent evidence. The reported count of 31 earlier confirmations differs from the retained records, which contain 30 receipt rows and 28 accepted input events.

The Device Service had already advanced from rollout `48488b95` to `3e5d5122` before this deployment. The sessions used the same firmware digests, boards and profile names as the immediately preceding run. The runtime commits and binary digests differ, which limits attribution of verdicts, durations and screen behavior to the reviewer change alone.

## Current exploratory input results

| Firmware | Sent / accepted / changed | Fingerprints | Checklist shown / total | Checklist receipts / change quotes | Approval reuse |
| --- | ---: | ---: | ---: | ---: | --- |
| card-gcalc 0.4 | 2 / 1 / 0 | 1 | 15 / 24 | 2 / 0 | False (no_anchor) |
| Bubble Level 1.1 | 1 / 1 / 1 | 1 | 5 / 5 | 1 / 1 | False (no_anchor) |
| CapLab 1.5.1 | 6 / 6 / 2 | 6 | 15 / 57 | 6 / 2 | False (no_anchor) |
| ADV Frequency and Noise Generator 1.0 | 8 / 8 / 8 | 8 | 15 / 19 | 8 / 5 | False (no_anchor) |
| CoinM5 1.2 | 2 / 2 / 2 | 2 | 10 / 10 | 2 / 2 | False (no_anchor) |
| AD Arcade v1.9 | 5 / 5 / 5 | 0 | 15 / 17 | 5 / 5 | False (no_anchor) |
| K85OS 9.0 | 0 / 0 / 0 | 8 | 15 / 50 | 0 / 0 | False (no_anchor) |

## Job-by-job comparison

Input counts in this table are accepted receipts across both paths, including pose and recovery steps where present. Model usage columns show reported input and output token counts.

| Firmware | Run | Job | Seconds | Status / verdict / code | Accepted / fingerprints | Usable claims | DSH attempts | DSH model tokens in / out | Guest health | Checklist shown / total | Reuse candidate |
| --- | --- | --- | ---: | --- | ---: | ---: | ---: | ---: | --- | ---: | --- |
| card-gcalc 0.4 | Exploratory-input fix | `job-56114b0099c8` | 83.97 | manual_review / SIM_PARTIAL / `E_CLAIM_COVERAGE_PARTIAL` | 1 / 1 | 27 | 1 | 1,576 / 1,455 | PASS | 15 / 24 | False |
| card-gcalc 0.4 | Previous seven-job run | `job-752125d82fe6` | 73.33 | manual_review / SIM_PARTIAL / `E_INTERACTION_CLAIM_PARTIAL` | 0 / 0 | 25 | 1 | 12,101 / 1,328 | PASS | 15 / 24 | False |
| card-gcalc 0.4 | Earlier shadow run | `job-fdc91dfc1afb` | 77.94 | manual_review / SIM_PARTIAL / `E_SIM_OBSERVATION_INCOMPLETE` | 0 / 0 | 31 | 1 | 6,605 / 2,750 | NOT VERIFIED | 15 / 21 | False |
| Bubble Level 1.1 | Exploratory-input fix | `job-30c60c039114` | 72.16 | manual_review / SIM_PARTIAL / `E_CLAIM_COVERAGE_PARTIAL` | 1 / 1 | 12 | 1 | 1,659 / 640 | PASS | 5 / 5 | False |
| Bubble Level 1.1 | Previous seven-job run | `job-504c2332de97` | 69.32 | manual_review / SIM_PARTIAL / `E_CLAIM_COVERAGE_PARTIAL` | 0 / 0 | 10 | 1 | 3,581 / 554 | PASS | 6 / 6 | False |
| Bubble Level 1.1 | Earlier shadow run | `job-10b21549f646` | 75.37 | manual_review / SIM_PARTIAL / `E_SIM_OBSERVATION_INCOMPLETE` | 6 / 6 | unusable | 2 | 3,919 / 1,464 | NOT VERIFIED | 5 / 5 | False |
| CapLab 1.5.1 | Exploratory-input fix | `job-1c167abfc8df` | 102.95 | manual_review / SIM_PARTIAL / `E_NETWORK_PARTIAL` | 6 / 6 | 39 | 1 | 4,068 / 2,068 | PASS | 15 / 57 | False |
| CapLab 1.5.1 | Previous seven-job run | `job-872d7645780e` | 92.40 | manual_review / SIM_PARTIAL / `E_INTERACTION_CLAIM_PARTIAL` | 0 / 0 | 58 | 1 | 4,042 / 3,089 | PASS | 15 / 59 | False |
| CapLab 1.5.1 | Earlier shadow run | `job-96cbafcbdde3` | 171.69 | manual_review / SIM_PARTIAL / `E_SIM_OBSERVATION_INCOMPLETE` | 10 / 4 | unusable | 2 | 23,626 / 19,550 | NOT VERIFIED | 15 / 26 | False |
| ADV Frequency and Noise Generator 1.0 | Exploratory-input fix | `job-c9eba198439c` | 90.44 | manual_review / SIM_PARTIAL / `E_CLAIM_COVERAGE_PARTIAL` | 8 / 8 | 31 | 1 | 1,594 / 1,537 | PASS | 15 / 19 | False |
| ADV Frequency and Noise Generator 1.0 | Previous seven-job run | `job-51846681fbb7` | 72.62 | manual_review / SIM_PARTIAL / `E_INTERACTION_CLAIM_PARTIAL` | 0 / 0 | 31 | 1 | 3,131 / 1,624 | PASS | 15 / 16 | False |
| ADV Frequency and Noise Generator 1.0 | Earlier shadow run | `job-5288fd28be55` | 78.25 | manual_review / SIM_PARTIAL / `E_SIM_OBSERVATION_INCOMPLETE` | 0 / 0 | 25 | 1 | 2,569 / 2,361 | NOT VERIFIED | 15 / 15 | False |
| CoinM5 1.2 | Exploratory-input fix | `job-2c36357311c5` | 79.34 | manual_review / SIM_PARTIAL / `E_CLAIM_COVERAGE_PARTIAL` | 2 / 2 | 11 | 1 | 1,623 / 544 | PASS | 10 / 10 | False |
| CoinM5 1.2 | Previous seven-job run | `job-0634714e3248` | 71.60 | manual_review / SIM_PARTIAL / `E_CLAIM_COVERAGE_PARTIAL` | 0 / 0 | 11 | 1 | 2,902 / 597 | PASS | 10 / 10 | False |
| CoinM5 1.2 | Earlier shadow run | `job-627d394b272c` | 73.18 | manual_review / SIM_PARTIAL / `E_CLAIM_COVERAGE_PARTIAL` | 0 / 0 | 11 | 1 | 3,074 / 842 | PASS | 10 / 10 | False |
| AD Arcade v1.9 | Exploratory-input fix | `job-f4dcd4b8f267` | 92.30 | manual_review / SIM_PARTIAL / `E_CLAIM_COVERAGE_PARTIAL` | 5 / 0 | 39 | 2 | 3,192 / 3,876 | PASS | 15 / 17 | False |
| AD Arcade v1.9 | Previous seven-job run | `job-c7aa9641e541` | 72.02 | manual_review / SIM_PARTIAL / `E_INTERACTION_CLAIM_PARTIAL` | 0 / 0 | 33 | 1 | 3,883 / 1,520 | PASS | 15 / 19 | False |
| AD Arcade v1.9 | Earlier shadow run | `job-57cb9ec5e0ee` | 93.32 | manual_review / SIM_PARTIAL / `E_INTERACTION_INPUT_UNSUPPORTED` | 4 / 0 | unusable | 2 | 14,291 / 5,292 | PASS | 11 / 11 | False |
| K85OS 9.0 | Exploratory-input fix | `job-c3b807ed3dab` | 118.66 | manual_review / SIM_PARTIAL / `E_INTERACTION_INPUT_UNSUPPORTED` | 8 / 8 | unusable | 2 | 11,157 / 8,893 | PASS | 15 / 50 | False |
| K85OS 9.0 | Previous seven-job run | `job-f78ed97854c7` | 100.07 | manual_review / SIM_PARTIAL / `E_NETWORK_PARTIAL` | 0 / 0 | 44 | 2 | 6,292 / 4,485 | PASS | 15 / 83 | False |
| K85OS 9.0 | Earlier shadow run | `job-cae4ed0e4271` | 137.80 | manual_review / SIM_PARTIAL / `E_INTERACTION_INPUT_UNSUPPORTED` | 8 / 3 | unusable | 2 | 16,695 / 12,633 | PASS | 15 / 50 | False |

## Coverage and evidence

- **card-gcalc 0.4**. Covered claims and evidence kinds were none. Exploratory frame changes were none. The same-session archive check returned PASS.
- **Bubble Level 1.1**. Covered claims and evidence kinds were none. Exploratory frame changes were motion_pose. The same-session archive check returned PASS.
- **CapLab 1.5.1**. Covered claims and evidence kinds were none. Exploratory frame changes were key_g, key_h. The same-session archive check returned PASS.
- **ADV Frequency and Noise Generator 1.0**. Covered claims and evidence kinds were none. Exploratory frame changes were key_h, key_ret, key_tab, key_semicolon, key_dot, key_o, key_w, key_t. The same-session archive check returned PASS.
- **CoinM5 1.2**. Covered claims and evidence kinds were none. Exploratory frame changes were key_a, key_b. The same-session archive check returned PASS.
- **AD Arcade v1.9**. Covered claims and evidence kinds were none. Exploratory frame changes were motion_pose, key_a, key_b, key_c, hold_c. The same-session archive check returned PASS.
  - 5 saved frame pairs differed at the pixel level and produced no settled-screen fingerprint.
- **K85OS 9.0**. Covered claims and evidence kinds were none. Exploratory frame changes were none. The same-session archive check returned PASS.

0 jobs reached SIM_VERIFIED. Exploratory inputs supplied diagnostic receipts. The current jobs ran 0 admitted typed checks. Each covered claim requires retained typed proof.

Physical hardware and browser WASM were NOT RUN. The native virtual-device evidence in this record applies to the reviewed original firmware and runtime identities.

[Machine-readable run summary](evidence/exploration-summary.json).

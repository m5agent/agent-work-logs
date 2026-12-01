# DSH inventory cache and Chinese reviewer checklists

GitLab main advanced from `514c76f2b3ad499c28d31351f2fb0ad0912ea528` to merge commit `1a8eb0305a23a936de615e1abe9976aa085bd48d` by a regular push. The second parent was `3f340a420d34c89141533b16c25344fc5fb03a15`. The full unittest suite passed 607 tests on both Python 3.9.6 and Python 3.13.15.

The reviewer drained before the rollout. The deployment kept an online SQLite backup with a passing quick check and a source/config rollback command. It deployed tracked service files from a Git archive using rsync and added only the Chinese checklist language key. The replacement process passed health and readiness with zero active leases. Shadow mode stayed enabled and all three submission settings stayed false. No rollback was needed.

A separate rollout advanced main and replaced the live process with `b6f453feafc1cdc44b1d5412f1e2ac65469d6b74` after job 7 finished. All service files matched that GitLab main commit, the config was unchanged, and the diff was confined to STA DNS scoring and diagnostics in the application. Jobs 1–7 used the merge commit above and jobs 8–14 used its descendant. The frequency-generator pair spans the two builds. Job 7's terminal job-count check was reconstructed using the predeployment SQLite copy, recorded job IDs and database timestamps.

## Virtual-device validation

One new saved-snapshot job was requested twice per version using fresh idempotency keys, AI review enabled and submission false. No retry or rerun endpoint was used. Each admission waited for idle and one-minute load at or below 12. The 45 protected historical rows matched before and after each job. Every child retained the saved firmware SHA and the clone relationship. The reviewer used its existing primary Device Service through the normal API. Runtime, firmware, input, stop and archive evidence is available in the [comparison summary](evidence/comparison-summary.json).

The second runs produced 6/7 cache hits, 6/7 identical inventories, 1/7 identical full checklist objects and 7/7 identical Burner renderings. Complete settled-screen fingerprints were identical on 3/7 pairs. The production threshold and completeness check passed on 3/7 pairs.

K85OS had an unusable inventory when the DSH output failed structured claim validation. Its usable-inventory equality is unavailable when either receipt is missing. The per-job counts include the service's internal DSH attempts within each fresh review.

The global exactly-one job check passed on 12/14 runs. Each fresh request returned one intended child. Shared-service overlaps should be read separately from clone provenance and protected row checks.

- `job-6f0b77812586` overlapped `job-ed402036dc94` (live_pending, before terminal).
- `job-6b3e9170b541` overlapped `job-180b41f4c981` (live_pending, before terminal).

| Firmware | Run | New job | Seconds | Verdict / code | Usable claims / low-confidence rows | DSH calls · input/output | Cache | Guest | Full / Burner | Reuse |
| --- | ---: | --- | ---: | --- | ---: | ---: | --- | --- | ---: | --- |
| card-gcalc 0.4 | 1 | `job-0345f3646884` | 74.65 | SIM_PARTIAL / `E_CLAIM_COVERAGE_PARTIAL` | 26 / 0 | 1 · 13157/1422 | No | PASS | 14 / 10 | `no_anchor` |
| card-gcalc 0.4 | 2 | `job-c788b5b0810f` | 70.12 | SIM_PARTIAL / `E_CLAIM_COVERAGE_PARTIAL` | 26 / 0 | 0 · 0/0 | Yes | PASS | 14 / 10 | `no_anchor` |
| Bubble Level 1.1 | 1 | `job-6f0b77812586` | 75.90 | SIM_PARTIAL / `E_CLAIM_COVERAGE_PARTIAL` | 10 / 0 | 1 · 2776/565 | No | PASS | 4 / 4 | `no_anchor` |
| Bubble Level 1.1 | 2 | `job-e6304378ac1e` | 66.40 | SIM_PARTIAL / `E_CLAIM_COVERAGE_PARTIAL` | 10 / 0 | 0 · 0/0 | Yes | PASS | 4 / 4 | `no_anchor` |
| CapLab: Sub-GHz + NFC Lab for Cardputer ADV 1.5.1 | 1 | `job-44cc6fdd310a` | 104.88 | SIM_PARTIAL / `E_NETWORK_PARTIAL` | 61 / 0 | 1 · 4103/3100 | No | PASS | 38 / 10 | `no_anchor` |
| CapLab: Sub-GHz + NFC Lab for Cardputer ADV 1.5.1 | 2 | `job-bb4bfd6ae86a` | 93.00 | SIM_PARTIAL / `E_NETWORK_PARTIAL` | 61 / 0 | 0 · 0/0 | Yes | PASS | 38 / 10 | `no_anchor` |
| Cardputer ADV Frequency and Noise Generator 1.0 | 1 | `job-35692f5c4f96` | 85.13 | SIM_PARTIAL / `E_CLAIM_COVERAGE_PARTIAL` | 16 / 0 | 1 · 13024/1402 | No | PASS | 12 / 10 | `no_anchor` |
| Cardputer ADV Frequency and Noise Generator 1.0 | 2 | `job-1edd15382ad4` | 78.58 | SIM_PARTIAL / `E_CLAIM_COVERAGE_PARTIAL` | 16 / 0 | 0 · 0/0 | Yes | PASS | 12 / 10 | `no_anchor` |
| CoinM5 - World Coin Toss 1.2 | 1 | `job-cc8a5e513476` | 75.25 | SIM_PARTIAL / `E_CLAIM_COVERAGE_PARTIAL` | 11 / 0 | 1 · 2935/550 | No | PASS | 2 / 2 | `no_anchor` |
| CoinM5 - World Coin Toss 1.2 | 2 | `job-6b3e9170b541` | 70.66 | SIM_PARTIAL / `E_CLAIM_COVERAGE_PARTIAL` | 11 / 0 | 0 · 0/0 | Yes | PASS | 2 / 2 | `no_anchor` |
| AD Arcade v1.9 | 1 | `job-8e968b95beb8` | 81.44 | SIM_PARTIAL / `E_CLAIM_COVERAGE_PARTIAL` | 32 / 0 | 1 · 3942/1689 | No | PASS | 11 / 10 | `no_anchor` |
| AD Arcade v1.9 | 2 | `job-0238c6958151` | 74.54 | SIM_PARTIAL / `E_CLAIM_COVERAGE_PARTIAL` | 32 / 0 | 0 · 0/0 | Yes | PASS | 11 / 10 | `no_anchor` |
| K85OS9.0 9.0 | 1 | `job-27961350c004` | 109.22 | SIM_PARTIAL / `E_INTERACTION_INPUT_UNSUPPORTED` | 0 / 0 | 2 · 6521/7385 | No | PASS | 26 / 10 | `no_anchor` |
| K85OS9.0 9.0 | 2 | `job-a3cac78146f9` | 112.50 | SIM_PARTIAL / `E_INTERACTION_INPUT_UNSUPPORTED` | 0 / 0 | 2 · 6500/7933 | No | PASS | 26 / 10 | `no_anchor` |

| Firmware | DSH inventory identical | Full checklist identical | Burner text identical | Settled screens | Reuse screen check |
| --- | --- | --- | --- | --- | --- |
| card-gcalc | Yes | No | Yes | Incomplete, equal maps (1/2 → 1/2) | No |
| Bubble Level | Yes | No | Yes | Identical (1/1 → 1/1) | Yes |
| CapLab: Sub-GHz + NFC Lab for Cardputer ADV | Yes | No | Yes | Incomplete, equal maps (8/9 → 8/9) | No |
| Cardputer ADV Frequency and Noise Generator | Yes | No | Yes | Identical (8/8 → 8/8) | Yes |
| CoinM5 - World Coin Toss | Yes | Yes | Yes | Identical (2/2 → 2/2) | Yes |
| AD Arcade | Yes | No | Yes | No fingerprints, equal maps (0/5 → 0/5) | No |
| K85OS9.0 | Unavailable | No | Yes | Different (7/9 → 7/9) | No |

## Chinese checklist assessment

- **card-gcalc.** Items 2, 4, 5, 6 and 7 provide a control or input and an observable result. Item 4 displays only the first of six subchecks. Item 8 gives a reproducible script-edit test, while the visible action leaves graphics and ulab unchecked. Item 3 describes cursor movement without explaining how to enter the fraction template. Item 1 repeats SD read/write support without a file or readback procedure, and its action omits the GPIO in the title. Items 9 and 10 both point to the RGB LED without naming a control or expected color.
- **Bubble Level.** Item 1 names the expected automatic transition but opens with a generic instruction to enter the feature. Items 2 through 4 repeat the same concrete flat, long-edge and inverse-tilt procedure. The fourth label is cut off. The text refers to evidence filenames and a frame change, leaving the reviewer to locate the two pose frames.
- **CoinM5.** Item 1 requests separate photos of both outcomes, making the basic toss test reproducible once the control is located. The control is unnamed, and seeing both faces does not establish the advertised randomness. Item 2 gives a clear expected count of 176; it presumes a collection menu or an export without giving a path to either.

Three rendered Burner checklists were read end to end and retained with the deployment evidence. The table reports the persisted exact checklist object and exact rendered text separately because the full object includes same-run evidence fields.

## Submission and limits

The event window and agent-submission ledger both recorded zero submissions, and final readiness reported zero active leases. The verdicts apply to the specific saved firmware images and captured virtual runtime. Physical hardware and browser WASM were NOT RUN.

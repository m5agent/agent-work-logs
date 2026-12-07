# m5stack/esphome #8: Chain Pedal component review

- Date: `2026-12-07`
- Result: `PARTIAL` (host-level review; one reproduced functional defect, no virtual pedal and no physical Chain Pedal)
- Work type: `pr_review`
- Source: https://github.com/m5stack/esphome/pull/8 (opened 2026-12-07T08:59:16Z by New-Kringster, open, no prior comments)
- Source version: PR head `2ab4731040efca7b73aa336330ba94b9e1da0ebd` on base `feat-m5-chain` (`02edef3c35d7431d0ced8b8f6932f929bb47a5d8`), 15 new files, 873 lines
- Environment: macOS arm64, Python 3.13.15, ESPHome 2026.11.0-dev from the PR checkout; ESP-IDF 5.5.6 for the target build; ESPHome **host** target plus a mock UART for the component tests; no Chain Pedal hardware and no Chain Pedal peripheral model in the local Device Service
- Evidence class: **host-level test** (ESPHome host target + mock UART) and **code-level verification** (target build, protocol cross-check against `m5stack/M5Chain@277dcfe8`, current-dev rebase build)

## Conclusion

The component matches M5Stack's own `ChainPedal` protocol: command codes
`0xE0`-`0xE5`, work modes 0/1, save-to-flash 0, report mode 1 and the
`0x0000`/`0x0400`/`0x0401` event layout all agree with
`m5stack/M5Chain@277dcfe8`. The target build and the PR's 10 host tests pass.
One functional issue and two non-blocking gaps remain:

1. **`pressed` can stop updating while the LEDs are animating.**
   `PEDAL_JOB_LEDS` (5) is ordered before `PEDAL_JOB_READ_BUTTON` (6), and
   `send_next_job_()` always picks the lowest pending job. A light effect
   queues a new LED job on every frame, so the LED job is always pending and
   wins over the button poll; separately, the only queue point for
   `READ_BUTTON` is `poll_next_()`, and the base scheduler skips
   `poll_next_()` while the instance has a pending request. Reproduced on the
   PR's own host harness with two variants: (a) poll queued by hand while a LED
   request is in flight — 0 button reads; (b) the base scheduler gate modelled
   — the poll is never called. Both give 10 LED requests and 0
   `GET_BUTTON_STATE`; `pressed` never updates. The click event still works
   because it is unsolicited. The fix needs both an independent due time for
   the button read (not only `poll_next_`) and a priority above the LED frame
   jobs.
2. **Forward compatibility (not introduced by this PR alone).**
   `m5_chain_pedal_light.h:24` uses the pre-2026.11 `get_view_internal()` /
   `ESPColorView` API. It compiles on `feat-m5-chain` but fails on current
   `dev` (`450cc2da7`, ESP-IDF 6.1.1) with
   `'get_view_internal' marked 'override', but does not override`. The same
   old API is still used by `m5_chain_rgb` and `m5_chain_mono` on this branch,
   so a rebase needs a branch-wide `ESPColorAccessor` migration; Voice
   Pyramid was migrated separately in PR #7.
3. **CODEOWNERS line not regenerated (minor).**
   `script/build_codeowners.py --check` fails on the base already, and the
   PR-specific `esphome/components/m5_chain_pedal/* @Jasionf` line is missing.

## Key evidence

- Target build: `esphome compile` on `esp32dev`/ESP-IDF 5.5.6 succeeds
  (`0x35ec0` bin, RAM 13.0 %, Flash 12.0 %, `config_hash=0xf1e80f0c`).
- Host tests: 10/10 pass with the PR's own suite after a local base-clock
  workaround; the workaround is a `m5_chain_base` host-clock issue, not a
  pedal change.
- Starvation reproduction: two host tests (`QueuedButtonPollLosesToLedJob` and
  `SchedulerNeverPollsWhileLedFramesKeepBusy`) both give
  `button_reads=0 total_writes=10` with one LED frame per poll cycle.
- Rebase build: current `dev` + the two Chain components fails at
  `m5_chain_pedal_light.h:24` / `:26`.
- Protocol table: all Pedal command codes and payloads match the vendor
  library; no mismatch found.

## Files

- `report.md`: full method, findings and limits
- `run.json`: structured record
- `evidence/`: sanitized test output, builds, protocol table and CODEOWNERS check
- `code/`: the starvation test added on top of the PR's harness and the build YAML

## Not covered

- `NOT RUN` virtual-device validation: the live Device Service has a
  `chain-captain` profile, but its `esp32sim.service_features` contains no
  Chain bus or Chain Pedal peripheral model, so press/LED frames cannot be
  injected or observed there.
- `NOT RUN` hardware validation: no Chain Captain or Chain Pedal on the bench;
  the author's Chain Captain run is the only hardware evidence.
- `NOT RUN` effects-vs-poll behavior on real hardware: the starvation was
  reproduced at host level only.

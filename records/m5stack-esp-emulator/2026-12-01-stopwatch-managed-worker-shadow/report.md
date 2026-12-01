# StopWatch managed Linux shadow worker

The resident managed service still uses the existing legacy profile. The new isolated worker has its own authenticated binding, OpenAPI digest, payload manifest and results volume. In two saved-job clones with submission disabled, the reviewer selected `stopwatch_preconfigured_sta` on `esp32sim/review-sta`. Both reached `SIM_VERIFIED`, completed all six original input actions and guest `Got IP:`, passed observation and finalized fixture-only capture isolation, and released their leases.

The candidate package adds an ARM64 esp32sim artifact from `b3593809c5079014eef8cbc3abd4bce94eb9901f` with the service-control overlay. It uses the explicit interpreter mode in this worker and binds an esp32sim NVS overlay only to the exact original StopWatch firmware and seed. The sealed relay admits the exact normalized firmware and pinned NVS for the restricted portable STA profile. The reviewer gates the exact job type and device behind its runtime-map flag and uses native framebuffer checkpoints for the saved actions. Legacy policy rules are still present in the relay.

The first shadow build skipped the control overlay because Git resolved the parent checkout during patch application. Its default execution exited early with SIGILL. An interpreter-only probe booted that build and failed typed button input. The corrected build reinitialized the scratch source repository, re-applied the overlay and verified it with a reverse check. Qualified runs use the corrected binary and interpreter. A corrected Linux JIT run remains unqualified.

The existing reviewer configuration has one managed-worker binding. A production change needs a separate StopWatch binding, or qualification of existing managed jobs before a whole-worker replacement. No such production binding was changed. The shadow package was drained and left available for a future review.

Issue [#238](https://github.com/m5agent/m5stack-esp-emulator/issues/238) remains open for the saved application navigation and the separate operational contract. The original StopWatch Settings path demonstrates STA. The generic same-board positive control proves the application protocols separately. [Original firmware and portable transport evidence](https://github.com/m5agent/agent-work-logs/blob/e7a5dfa3b10791ce9daf4929d7d7dc62dfb5c431/records/m5stack-esp-emulator/2026-12-01-stopwatch-portable-review-sta/report.md)

This is virtual-device validation.

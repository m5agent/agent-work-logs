# esp32sim resident Device Service rollout

The candidate source tree matched merged main commit `df8050d7199382d9fa9bae70fa7f1851ca947ccc`.
An isolated Device Service instance qualified the exact native runtime and
browser bundle before the resident switch. The rollout retains native QEMU,
C6 QEMU and esp-emu as legacy options. Details for the public qualification
are archived separately.
[Qualification record](https://github.com/m5agent/agent-work-logs/tree/dc6ceb6d0b2913b8d7f01a285570ebe22eb91b79/records/m5stack-esp-emulator/2026-11-27-esp32sim-release)

The worker had zero live sessions immediately before the switch. The first
gateway verifier requested the unexposed manifest route, obtained HTTP 404
and restored the prior listeners. The second attempt verified the manifest
at the native service and compared the gateway's allowlisted assets and
proxied API. Its applied time is `2026-11-27T02:02:27.747529+00:00`.

The resident API served the new runtime metadata. Separate guest sessions
verified CoreS3 touch, Cardputer-ADV keyboard and the qualified Tab5 v2.5.4
launcher and ADC gesture. The workflow exported evidence before stopping each,
retained history and verified zero active leases. The gateway served the
new browser runtime manifest.

The operator-only rollout contains `rollback-command.txt` with the original
invocation and the rollback helper command. Environment data and deployment
addresses stay in the private rollout. The [summary](evidence/resident-summary.json)
records only sanitized hashes and checkpoints.

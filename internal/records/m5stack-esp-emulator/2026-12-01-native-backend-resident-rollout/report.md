# Resident rollout for the esp32sim backend and six defaults

Rollout `b67327f3bcd48d0d833eea38dc97840006a09a56-esp32sim-backend-complete-20261201` contains the merged Device Service source and the pinned native fork at `4f6d17deff0c635f9b07bdc2c718221bcde8a0d9`. The staged and merged source trees differ by no files. The watcher preflight used the identical runtime, catalog and tools. Its only later source change was the updated contract test enumerating the default devices.

| Component | Cutover in Asia/Shanghai |
| --- | --- |
| Device Service `8787` and gateway `18787` | 2026-12-01 00:59:05.935 |
| Reviewer Device Service `18853` | 2026-12-01 00:59:32.345 |
| Firmware reviewer code and map | 2026-12-01 00:59:56.389 |

The live Device Service and review worker were idle before their separate cutovers. Code and configuration backups preceded the reviewer restart. Database, job storage, submission settings and the existing LAN browser asset manifest were preserved. The reviewer starts its five Atom S3 startup routes with the qualified overlay. Tab5 and all other unmapped reviewer jobs retained the prior selection. The live catalog returned 30 esp32sim defaults, five QEMU defaults and the CardputerZero external backend.

Four gateway canary leases completed with evidence and stopped history. The first parallel reviewer pair returned a native control handshake failure and a QEMU serial flash transfer failure. The isolated native and QEMU retries both reached `SIM_VERIFIED` with submission disabled. The same new rollout's exact managed StopWatch review completed its setup and DHCP but remained `SIM_PARTIAL / E_NETWORK_PARTIAL`.

## Rollback

The release directory includes `rollback-all.sh` and individual rollback commands. Run after user sessions and the review queue drain. The wrapper restores reviewer code and config, then the reviewer Device Service launcher, then the ordinary Device Service and gateway. Use each script's health readback. The review database and job directories are independent of the release and are preserved across rollback.

The prior releases `d7ef480b` and `c0027971` and the running-process dependencies `afd1c635` and `cc25a8a8` were retained. The obsolete `07171370` rollout was removed. The additional `6f138dc9` holds the currently loaded native code for a separate Device Service listener on port `8799` and three existing QEMU processes, so it was retained. The rollout did not change that service.

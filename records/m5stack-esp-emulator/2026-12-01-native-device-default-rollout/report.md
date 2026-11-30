# PaperColor, StackChan and Tab5 native defaults

Service [PR #332](https://github.com/m5agent/m5stack-esp-emulator/pull/332) merged as `601e68fba1efc39eaa821097955dc13707f86c89`. The merged tree matched candidate `f51e72ee2d4f88c3fed3621e3d9ce62ae2406903`. The runtime pin was `95b970d526e7335188c3ea237819f7c7e1bcb089`. Both CI checks passed. The release had 2,606 Python platform tests with nine skips, 379 reviewer tests, and passing catalog, profile, coverage, snapshot, PR scope and whitespace checks.

| Scope | Staging | Resident |
| --- | --- | --- |
| PaperColor, StackChan and Tab5 watcher | 6/6 PASS | 3/3 PASS |
| PaperColor and StackChan startup reviews | Both `SIM_VERIFIED` | Both `SIM_PARTIAL` |
| Tab5 saved UserDemo crop and speaker job | `SIM_VERIFIED` | `SIM_PARTIAL` |

The live watcher submitted one runtime-omitted session per board. The selected runtime was esp32sim. Each lease returned serial, frame, device state, events, QOM and Flash snapshots and diffs, an evidence archive and stopped history. All three leases stopped.

The primary and gateway switched at 07:08:13 Asia/Shanghai. The separate review worker switched at 07:08:40 and the reviewer profile reloaded at 07:08:53. The review queue and worker leases were empty at both stages. The three resident reviews reported `E_SIM_OBSERVATION_INCOMPLETE`. Tab5 and PaperColor hit read timeouts, and StackChan entered a terminal state after a zero-exit guest process. All three confirmed selection of esp32sim. Earlier staged reviews of the same firmware and profile completed on the same pin. The reviewer profile rolled back at 07:15:35 and the worker at 07:15:50. The previous five Atom startup routes and existing flag value were restored. The primary remained on PR #332. The release contains separate primary, review worker and reviewer profile rollback commands and the pre-change backups.

| Device | Ordinary resident default |
| --- | --- |
| Atom EchoS3R, AtomS3U, AtomS3R-CAM, AtomS3R-M12, AtomS3 Lite | esp32sim |
| Basic v2.7 | esp32sim |
| PaperColor | esp32sim |
| StackChan | esp32sim |
| Tab5 | esp32sim |
| StickS3 | QEMU |
| StopWatch | QEMU |

These are virtual-device results. Physical hardware was not run. [PaperColor and StackChan paired qualification](https://github.com/m5agent/agent-work-logs/blob/a3a1e192794e3e7e795a7c58c500e6cdaf01bce1/records/m5stack-esp-emulator/2026-12-01-native-papercolor-stackchan-defaults/report.md) [Tab5 paired qualification](https://github.com/m5agent/agent-work-logs/blob/2d555d6115dc55b1172e0861b460f0a557a837d1/records/m5stack-esp-emulator/2026-12-01-native-tab5-review-playback/report.md)

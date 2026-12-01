# Final native Device Service and reviewer rollout

| Service scope | Release | Final applied time on December 1, Asia/Shanghai |
| --- | --- | --- |
| Primary and gateway | [PR #332](https://github.com/m5agent/m5stack-esp-emulator/pull/332), `601e68fba1efc39eaa821097955dc13707f86c89` | 07:08:13.635 |
| Scoped native reviewer startup | [PR #333](https://github.com/m5agent/m5stack-esp-emulator/pull/333), `67952d342fae1f4766585c13799c90a2146801e5` | worker at 07:50:00.192, profile at 07:50:03.635 |
| Native reviewer frame deadline | [PR #334](https://github.com/m5agent/m5stack-esp-emulator/pull/334), `a70a9088b5b1469353d1829ec7d1413638c5f608` | worker at 08:10:48.498, Tab5 profile at 08:12:59.713 |

The primary watcher canaries for PaperColor, StackChan and Tab5 passed with runtime omitted. The first review attempt was rolled back. During the retry, PaperColor and StackChan reached SIM_VERIFIED. Tab5 temporarily used its QEMU reviewer route while native framebuffer replies still hit the 10-second command deadline. The scoped frame-only change matched the 15-second stream budget, reproduced the former failure in an isolated A/B run, and passed the live Tab5 crop and speaker replay. The queue and worker leases drained before each operational change. [Primary watcher and first rollback evidence](https://github.com/m5agent/agent-work-logs/blob/06532c4c51de3d1c867d991d8094811dc5c72a75/records/m5stack-esp-emulator/2026-12-01-native-device-default-rollout/report.md) [Frame reply A/B comparison](https://github.com/m5agent/agent-work-logs/blob/01bb7964421d030cae1d7e26f674d69706d1d501/records/m5stack-esp-emulator/2026-12-01-native-frame-reply-deadline/report.md)

The reviewer flag is enabled for startup on Atom EchoS3R, AtomS3U, AtomS3R-CAM, AtomS3R-M12, AtomS3 Lite, PaperColor and StackChan, plus Tab5's saved UserDemo touch and speaker job. Basic v2.7 retains its reviewer route. StickS3 and StopWatch retain QEMU as their ordinary default. Submission settings were preserved.

Both active rolls carry role-specific rollback commands. Retention keeps each live package, its prior two releases, and the releases referenced by running processes. No package met the removal criteria.

The separate managed Linux worker remains on its existing service. Its sealed native StopWatch candidate passed two shadow reviews and was drained. [Managed StopWatch candidate](https://github.com/m5agent/agent-work-logs/blob/967eb175284aeed8fbf231824a3d7ab0a455d1e1/records/m5stack-esp-emulator/2026-12-01-stopwatch-managed-worker-shadow/report.md)

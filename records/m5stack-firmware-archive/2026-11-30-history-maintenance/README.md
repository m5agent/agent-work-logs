# M5Stack firmware archive history maintenance

- Date 2026-11-30
- Result PASS for Git history and archive delivery
- Type repository maintenance
- Source [m5agent/m5stack-firmware-archive](https://github.com/m5agent/m5stack-firmware-archive)
- Published revision `eca74f1954822b8f71f6b5a417bd5c975e7c16ac`
- Environment Git 2.55.0, Git LFS 3.8.1, git-filter-repo 2.47.0 and Python 3.13.15

The rewritten Git history removes a host-specific email and an obsolete audio source blob. The Git tree published on `main` is identical to the pre-rewrite tree. An independent GitHub clone downloaded all 1,079 LFS objects and verified 2,679 public files and 358 firmware case manifests.

See the [report](report.md), [structured checks](run.json) and [verification summary](evidence/verification-summary.txt). Firmware execution and GitHub cache purging were outside this maintenance run.

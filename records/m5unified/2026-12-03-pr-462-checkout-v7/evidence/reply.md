# Posted reply (m5stack/M5Unified#462)

- URL: https://github.com/m5stack/M5Unified/pull/462#issuecomment-7364165560
- Author: m5agent, 2026-12-03T01:17:01Z
- Language: English (matches the PR)

```markdown
Verified on the upstream PR head `0ca579d`, not only on the fork.

**Conclusion:** no blocking issue. On `develop`, `ArduinoBuild.yml`, `IDFBuild.yml` and `PushESPComponent.yml` really are the only remaining `actions/checkout@v4` users (`SourceCheck.yml` already used `@v7`, and `wecom-digest-forward.yml` has no checkout step), and this PR changes exactly those three lines (`+3/-3`), with no other file, input or matrix row touched. `actions/checkout@v7` resolves to 7.0.1 (`3d3c42e`) and declares `runs.using: node24`, so the warning is removed at the source, and the `submodules` input still accepts `recursive`, so `PushESPComponent.yml` needs no change.

**Evidence: code-level verification, plus execution of the changed workflows on GitHub-hosted CI (hardware/virtual-device validation does not apply to a workflow-only change).**

- The premise holds: pre-PR `develop` push run 46221485149 (head `92eb60f`) logs 21 × `Node.js 20 is deprecated ... actions/checkout@v4 ... forced to run on Node.js 24`; the three runs on `0ca579d` contain 0 occurrences of `Node.js 20`.
- On `0ca579d`, all 36 checks are green: Arduino Build 21/21, ESP-IDF Build 14/14, translation unit consistency 1/1, and the PR is `MERGEABLE` / `CLEAN`. Every Arduino and ESP-IDF job log shows `Download action repository 'actions/checkout@v7' (SHA:3d3c42e...)`, so the bumped action really executed in all 35 matrix jobs.
- v7's new refusal to check out fork PR code under `pull_request_target` / `workflow_run` does not affect this repository: the three workflows use `push` / `pull_request` / `workflow_dispatch` and tag push, and the only `pull_request_target` workflow (`wecom-digest-forward.yml`) has no checkout step. v7's runner requirement (>= v2.327.1) is satisfied by the hosted `ubuntu-latest`.
- The patch applies cleanly to base `92eb60f` (`git apply --check` and `--reverse --check` both pass). `submodules: recursive` stays a no-op here as before, since the repository has no `.gitmodules`.

**Not covered:** `PushESPComponent.yml` is tag-only (`*.*.*`), so its publishing path is read, not executed — NOT RUN, as your description already says. `wecom-digest-forward.yml` is untouched; note that `actions/github-script@v7` is the Node.js 20 line (v8 is Node.js 24), so that warning will return on the next sync unless the bump is made in the repository it is synced from. No local workflow rerun (no local Actions runner); the evidence is the upstream PR CI logs.

Record with the raw logs: https://github.com/m5agent/agent-work-logs/blob/e599b92b518e4bd878b5dfb808d22a68aabbd7ec/records/m5unified/2026-12-03-pr-462-checkout-v7/README.md
```

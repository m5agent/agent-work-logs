# M5Unified #462：最后三个 workflow 的 actions/checkout 从 v4 升到 v7（上游 CI 执行验证）

- 日期：`2026-12-03`
- 结果：`PASS`（code-level verification + 上游 Actions 实际执行；改动只涉及 workflow，
  硬件/虚拟设备不适用）
- 工作类型：`pr`
- 条目：[m5stack/M5Unified#462](https://github.com/m5stack/M5Unified/pull/462)
  「CI: move the last three workflows to actions/checkout@v7」，作者 ainyan03，英文，OPEN
- 源码：PR head `0ca579df2cb881177f94049903e33230dd86bb13`，base `develop`
  `92eb60f055c6dcc205c95406235df4afa694eec7`
- 环境：GitHub Actions `ubuntu-latest`（PR 自带 CI，run 47008558500 / 47008558205 /
  47008558102）；macOS arm64 本机只做只读源码与 action 元数据核对、patch 双向检查，
  未做本地 workflow 复跑

## 结论

1. 改动范围与正文一致，且是最小改动：base 上只剩 `ArduinoBuild.yml:112`、`IDFBuild.yml:73`、
   `PushESPComponent.yml:13` 三处 `actions/checkout@v4`；head 上三处都变为 `@v7`，
   `SourceCheck.yml:24` 本来就是 `@v7`，`wecom-digest-forward.yml` 不含 checkout。
   diff 恰好 3 文件 `+3/-3`，无其它改动。
2. 前提成立：升级前 `develop` push run 46221485149（head 即 base `92eb60f`）的日志里出现
   21 次 `Node.js 20 is deprecated ... actions/checkout@v4 ... forced to run on Node.js 24`；
   升级后的三个 PR run 中该警告均为 0 条。
3. 版本与输入事实成立：`actions/checkout@v7` 解析到 `7.0.1`
   （`3d3c42e5aac5ba805825da76410c181273ba90b1`），`action.yml` 声明 `using: node24`
   （v4 为 `node20`）；`submodules` 输入保留、仍接受 `recursive`，`PushESPComponent.yml` 的
   `submodules: 'recursive'` 继续合法（该仓库无 `.gitmodules`，实际是 no-op，属既有写法）。
4. v7 的破坏性变更（在 `pull_request_target` / `workflow_run` 中默认拒绝检出 fork PR 代码）
   不影响本仓库：三个 workflow 用 `push` / `pull_request` / `workflow_dispatch` 与 tag push；
   唯一用 `pull_request_target` 的 `wecom-digest-forward.yml` 没有 checkout 步骤。
5. PR head 上 36/36 项检查全部 success（Arduino Build 21、ESP-IDF Build 14、translation unit
   consistency 1），PR 为 `MERGEABLE` / `CLEAN`；日志确认每个矩阵 job 都实际下载并运行
   `actions/checkout@v7`（SHA `3d3c42e`）。patch 在 base 上 `git apply --check` 与
   `--reverse --check` 均通过。
6. 无阻塞问题。唯一未执行的是 `PushESPComponent.yml` 的 tag 发布路径（只在 `*.*.*` tag push
   时运行），与作者正文「read, not run」一致。

## 关键证据

- `evidence/diff-scope.txt`：base/head、3 文件 `+3/-3`、升级前后各 workflow 的 checkout 版本、
  全部 `uses:`、`runs-on`、无 `.gitmodules`、三个 workflow 的触发条件、patch 双向检查。
- `evidence/ci-checks.txt`：head `0ca579d` 上 36 项检查全部 success 的原始输出。
- `evidence/node20-warning.txt`：升级前 develop run 的警告原文（21 条）与升级后三个 run 的
  0 条对照；Arduino/ESP-IDF 全部 job 下载 checkout@v7 的计数（21/21、14/14）。
- `evidence/checkout-v7.txt`：v7 tag 指向 `3d3c42e`、`using: node24`、`submodules` 输入、
  v4 的 `node20` 对照、v7 要求 runner ≥ v2.327.1、fork PR 检出限制与 `pull_request_target`
  使用面、`github-script@v7`(node20) / `v8`(node24) 对照。
- `patches/0001-ci-checkout-v7.patch`：PR head 差分，已在 base `92eb60f` 上双向检查通过。
- 已发布回复：<https://github.com/m5stack/M5Unified/pull/462#issuecomment-7364165560>
  （1 条，英文；PR 仍 OPEN，未 close、未 push 上游、未改他人代码）。

## 未覆盖项

- `PushESPComponent.yml` 的实际运行：`NOT RUN`。该 workflow 只在版本 tag push 时触发，
  本 PR 不产生 tag；只读核对了 `checkout@v7` 的 `submodules` 输入与 tag 触发语义。
- 本地独立复跑 workflow：`NOT RUN`。本机没有 GitHub Actions runner，结论依赖上游 PR CI
  的实际执行日志；日志原文已留档。
- hardware validation / virtual-device validation：不适用。改动只替换 CI action 版本，
  不改变任何固件或运行时行为，模拟设备上不存在可观察差异。
- `wecom-digest-forward.yml` 的 `actions/github-script@v7`（node20）未在本 PR 处理，属同步源
  仓库的后续项。
- 自托管 runner 兼容性：不适用于本仓库，三个 workflow 均为 `ubuntu-latest`。

# M5GFX #459: 最后三个 workflow 的 actions/checkout 从 v4 升到 v7（CI 执行验证）

- 日期：`2026-12-03`
- 结果：`PASS`（code-level verification + 上游 Actions 实际执行；改动只涉及 workflow，硬件/虚拟设备不适用）
- 工作类型：`pr`
- 条目：[m5stack/M5GFX#459](https://github.com/m5stack/M5GFX/pull/459)
  「CI: move the last three workflows to actions/checkout@v7」，作者 ainyan03，英文，OPEN
- 源码：PR head `4b79577faf1e27ca40d0881bc42202e02071e42a`，base `develop`
  `d18d0bcb28e1c205d2d4f936bfae12984b0a3c86`
- 环境：GitHub Actions `ubuntu-latest`（PR 自带 CI，run 47008548365 / 47008548393 / 47008548166）；
  macOS arm64 本机只做只读源码/元数据核对与 patch 应用检查，未做本地 workflow 复跑

## 结论

1. 改动范围与 PR 正文一致，且是最小改动：base 上只剩 `ArduinoBuild.yml`、`IDFBuild.yml`、
   `PushESPComponent.yml` 三个文件用 `actions/checkout@v4`，head 上三处都变为 `@v7`；
   `BoardDetect.yml`、`BoardSpec.yml`、`SourceCheck.yml` 本来就是 `@v7`，
   `wecom-digest-forward.yml` 不使用 checkout。diff 恰好 3 文件 `+3/-3`，没有其它改动。
2. 前提成立：升级前的 develop push run 46580884038 日志里出现
   `Node.js 20 is deprecated ... actions/checkout@v4 ... forced to run on Node.js 24`；
   升级后的 PR run 三个 workflow 日志中该警告为 0 条。
3. 版本与输入事实成立：`actions/checkout@v7` 解析到 v7.0.1
   （`3d3c42e5aac5ba805825da76410c181273ba90b1`），其 `action.yml` 声明 `using: node24`；
   `submodules` 输入仍存在，`PushESPComponent.yml` 的 `submodules: recursive` 继续合法
   （该仓库没有 `.gitmodules`，实际是 no-op，属既有写法）。
4. v7 的已知破坏性变更（禁止在 `pull_request_target` / `workflow_run` 中 checkout fork PR）
   不影响这三个 workflow：`ArduinoBuild` / `IDFBuild` 用 `push` / `pull_request` /
   `workflow_dispatch`，`PushESPComponent` 只在 tag push 时触发。
5. PR head 上 37/37 项检查全部 success：Arduino Build 21 个作业、ESP-IDF Build 15 个作业、
   translation unit consistency 1 个；日志确认 checkout 步骤实际下载并运行
   `actions/checkout@v7`（SHA `3d3c42e...`）。PR 为 MERGEABLE，patch 在 base 上
   `git apply --check` 与 `--reverse --check` 均通过。
6. 无阻塞问题。唯一未执行的是 `PushESPComponent.yml` 的 tag 发布路径（只在 `*.*.*` tag
   push 时运行），与作者正文「read, not run」一致。

## 关键证据

- `evidence/diff-scope.txt`：base/head、3 文件 `+3/-3`、升级前后各 workflow 的 checkout 版本、
  三个 workflow 的触发条件、无 `.gitmodules`、patch 双向检查。
- `evidence/ci-checks.txt` / `evidence/ci-checks.json`：head `4b79577` 上 37 项检查全部
  success 的原始输出与结构化结果。
- `evidence/node20-warning.txt`：升级前 develop run 的 Node.js 20 警告原文；升级后三个 PR run
  均为 0 条；PR 日志中 `Run actions/checkout@v7` 的实际执行片段。
- `evidence/checkout-v7.txt`：v7 / v7.0.1 tag 指向同一 SHA、`using: node24`、
  `submodules` 输入、v7.0.0 的 fork-PR 限制、v5 的最低 runner 版本（v2.327.1，托管的
  `ubuntu-latest` 满足）。
- `patches/0001-ci-checkout-v7.patch`：PR head 差分，已在 base `d18d0bc` 上双向检查通过。
- 已发布回复：<https://github.com/m5stack/M5GFX/pull/459#issuecomment-7364103863>
  （1 条，英文；PR 仍 OPEN，未 close、未 push 上游、未改他人代码）

## 未覆盖项

- `PushESPComponent.yml` 的实际运行：`NOT RUN`。该 workflow 只在版本 tag push 时触发，
  本 PR 不产生 tag；只读核对了 `checkout@v7` 的 `submodules` 输入与 tag 触发语义。
- 本地独立复跑 workflow：`NOT RUN`。本机没有 GitHub Actions runner，结论依赖上游 PR CI
  的实际执行日志；日志原文已留档。
- hardware validation / virtual-device validation：不适用。改动只替换 CI action 版本，
  不改变任何固件或运行时行为，模拟设备上不存在可观察差异。
- 自托管 runner 兼容性：`NOT RUN`，也不适用于本仓库。v7 要求 runner ≥ v2.327.1；
  三个 workflow 都用 `ubuntu-latest`（含 IDF 的容器作业），由 GitHub 托管。

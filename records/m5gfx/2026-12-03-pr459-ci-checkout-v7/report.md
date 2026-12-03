# M5GFX #459 workflow checkout 升级 报告

## 背景

- 来源：<https://github.com/m5stack/M5GFX/pull/459>（作者 ainyan03，英文，OPEN，外部 fork）
- 现象或需求：develop 上每次 Actions 运行都提示 `actions/checkout@v4` 目标 Node.js 20，
  被强制在 Node.js 24 上运行。PR 把仍在用 v4 的三个 workflow 升到 `actions/checkout@v7`。
- 目标：只读核验改动是否完整、前提是否成立、v7 的行为差异是否影响这三个 workflow，
  以及 PR 自带 CI 是否在上游 head 上真正通过。

## 结论

- 状态：`PASS`（code-level verification + 上游 CI 实际执行）
- 根因或关键判断：三个文件是 develop 上最后的 v4 使用者；v7 使用 Node.js 24，
  `submodules` 输入未变；v7 对 `pull_request_target` / `workflow_run` 的 fork PR 限制
  与这三个 workflow 的触发方式不冲突。
- 改动范围：`.github/workflows/ArduinoBuild.yml`、`IDFBuild.yml`、`PushESPComponent.yml`
  各 1 行，`actions/checkout@v4` → `@v7`，共 `+3/-3`。

## 证据

### 代码或配置

```text
ArduinoBuild.yml:113        - uses: actions/checkout@v4
                            + uses: actions/checkout@v7
IDFBuild.yml:75             - uses: actions/checkout@v4
                            + uses: actions/checkout@v7
PushESPComponent.yml:13     - uses: actions/checkout@v4
                            + uses: actions/checkout@v7
```

- base 上其余 workflow：`BoardDetect` / `BoardSpec` / `SourceCheck` 已是 `@v7`；
  `wecom-digest-forward` 不含 checkout，只用 `actions/github-script@v7`。
- `actions/checkout@v7` → v7.0.1（`3d3c42e5aac5ba805825da76410c181273ba90b1`），
  `action.yml` 为 `runs.using: node24`；`submodules` 输入仍在，语义未变。
- 三个 workflow 的触发器分别是 `push`(paths)/`pull_request`/`workflow_dispatch` 和
  tag `push`，没有 `pull_request_target` 或 `workflow_run`。
- 仓库没有 `.gitmodules`，`PushESPComponent` 的 `submodules: recursive` 不产生额外动作。

### 执行

- 环境：GitHub Actions `ubuntu-latest`；PR head `4b79577faf1e27ca40d0881bc42202e02071e42a`。
- 命令与结果：
  - `gh pr checks 459` → 37/37 `pass`（Arduino 21、IDF 15、translation unit 1）。
  - `gh run view 47008548365 --log` → `Run actions/checkout@v7` 出现在每个 Arduino 作业；
    该 run 中 `Node.js 20 is deprecated` 计数为 0。
  - 同一检查用于 run 47008548393（IDF）与 47008548166（translation unit）：均为 0。
  - 对照：升级前 develop push run 46580884038 的日志含
    `Node.js 20 is deprecated ... actions/checkout@v4 ... forced to run on Node.js 24`。
  - `git apply --check` 与 `git apply --reverse --check` 在 base `d18d0bc` 上均通过。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| workflow 解析 | PASS | 7 个 workflow YAML 均可解析；GitHub 在 PR head 上成功加载并调度三个 workflow |
| action 解析 | PASS | 日志显示下载 `actions/checkout@v7` SHA `3d3c42e...`；`using: node24` |
| CI 执行 | PASS | PR head 37/37 检查 success；三个 run 的 checkout 步骤实际运行 |
| 警告消除 | PASS | 升级前 run 有 Node.js 20 警告，升级后三个 PR run 均为 0 条 |
| 全量检查 | PASS | 37/37（Arduino 21 + IDF 15 + translation unit 1） |
| tag 发布路径 | NOT RUN | `PushESPComponent.yml` 只在 `*.*.*` tag push 时运行 |
| 硬件/虚拟设备 | 不适用 | 仅 CI action 版本变化，无固件行为差异 |

## 验证边界

- `PushESPComponent.yml` 未实际运行：PR 不带 tag，且它只在发布 tag 上触发。已只读确认
  `checkout@v7` 仍接受 `submodules` 输入、tag push 的默认 checkout 语义未变。
- 无本地独立复跑：本机不是 Actions runner，无法在本机重放托管 runner 的 action 下载与
  Node 运行时；证据为上游 CI 的原始日志（已保存）。
- v7 的最低 runner 版本是 v2.327.1；本仓库全部使用 GitHub 托管 `ubuntu-latest`，
  不存在自托管 runner 版本风险。
- 没有在真实固件或虚拟设备上做验证，因为该改动不改变任何被构建代码或运行时路径。

## 风险与回滚

- 风险：`PushESPComponent.yml` 的发布路径未在 CI 中演练，若 v7 在其 tag 环境下有未预期
  行为，只会在下一次版本发布时暴露；回滚为把三处 `@v7` 改回 `@v4`（或固定到 v7 的
  完整 SHA）。
- 未执行关闭、合并、push 上游或修改他人仓库；仅发布一条英文评论。

## 已发布回复

- <https://github.com/m5stack/M5GFX/pull/459#issuecomment-7364103863>
  （英文，1 条；PR 保持 OPEN，未 close、未 push 上游、未改他人代码）

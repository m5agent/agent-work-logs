# M5Unified #462 评审报告

## 1. 背景

`m5stack/M5Unified` PR #462（作者 ainyan03，分支 `ci_checkout_v7` → `develop`）称：`develop`
上每次运行都会警告 `actions/checkout@v4` 面向 Node.js 20、被 runner 强制以 Node.js 24 运行；
本 PR 把最后三个仍用 v4 的 workflow 升到 `actions/checkout@v7`。

正文另称：其它 workflow 已是 v7；`PushESPComponent.yml` 只传了 `submodules: recursive` 一个
输入、输入不变；`wecom-digest-forward.yml` 仍用 `actions/github-script@v7`（Node.js 20），
因该文件从另一仓库同步而来故未动。

本次只做只读评审 + 一条英文回复，不改代码、不 push、不关闭 PR。

## 2. 方法

1. `gh pr view 462` 读取正文、评论（0）、评审（0）、改动文件（3）。
2. `gh pr diff` 与 `git diff origin/develop...pr462` 核对改动面。
3. 在 base 与 head 上分别 grep `.github/workflows/**` 的 `actions/checkout@`、`actions/github-script@`、
   `runs-on`、`uses:`，核对「只剩三个 v4」「全部 `ubuntu-latest`」。
4. 直接读上游 action 元数据：`actions/checkout` 的 `v4` / `v7` 与 `actions/github-script` 的
   `v7` / `v8` 的 `runs.using`，以及 v7 的 `submodules` 输入定义。
5. 找升级前的 `develop` push run（46221485149，head 即 base），统计 Node.js 20 警告。
6. 等本 PR head 的 Arduino Build / ESP-IDF Build / SourceCheck 跑完，读结论与日志，统计警告与
   checkout 下载次数。
7. 在 base 上做 patch 双向检查。

## 3. 事实

### 3.1 改动面

单提交 `0ca579d`，相对 `develop`（`92eb60f`）只改 3 个文件各 1 行，合计 `+3/-3`：

- `.github/workflows/ArduinoBuild.yml:112`：`actions/checkout@v4` → `@v7`
- `.github/workflows/IDFBuild.yml:73`：同上
- `.github/workflows/PushESPComponent.yml:13`：同上（保留 `with: submodules: 'recursive'`）

### 3.2 「最后三个 v4」属实

base 上 `ArduinoBuild.yml:112`、`IDFBuild.yml:73`、`PushESPComponent.yml:13` 为 `@v4`；
`SourceCheck.yml:24` 已是 `@v7`；`wecom-digest-forward.yml` 不含 checkout。head 上四处 checkout
全部为 `@v7`，仓库内 `@v4` 归零。

### 3.3 Node.js 运行时确实切换

- `actions/checkout@v4`：`using: node20`
- `actions/checkout@v7`：`using: node24`，tag `v7` = `7.0.1` = `3d3c42e`
- `actions/github-script@v7`：`node20`；`v8`：`node24`

升级前 `develop` push run 46221485149 有 21 条
`##[warning]Node.js 20 is deprecated ... actions/checkout@v4 ... forced to run on Node.js 24`；
升级后 Arduino、ESP-IDF、SourceCheck 三个 run 中该字符串为 0 条。

### 3.4 输入与 runner 兼容

`checkout@v7` 的 `submodules` 输入仍在，接受 `true` / `recursive`，默认 `false`；
`PushESPComponent.yml` 无需调整（该仓库无 `.gitmodules`，该输入当前是 no-op，属既有写法）。
v7 要求 runner ≥ v2.327.1；五个 workflow 的 `runs-on` 全是 `ubuntu-latest`（GitHub 托管），
不涉及自建 runner 升级。

### 3.5 v7 的 fork PR 检出限制不适用

v7 默认拒绝在 `pull_request_target` / `workflow_run` 中检出 fork PR 代码。本仓库三个被改
workflow 使用 `push` / `pull_request` / `workflow_dispatch` 与 `*.*.*` tag push；唯一使用
`pull_request_target` 的 `wecom-digest-forward.yml` 没有 checkout 步骤，因此不受影响。

### 3.6 CI 实际结果（head `0ca579d`）

- Arduino Build run [47008558500](https://github.com/m5stack/M5Unified/actions/runs/47008558500)：
  `success`，21/21 job；每个 job 日志都有
  `Download action repository 'actions/checkout@v7' (SHA:3d3c42e...)`。
- ESP-IDF Build run [47008558205](https://github.com/m5stack/M5Unified/actions/runs/47008558205)：
  `success`，14/14 job；同样每个 job 都解析到 checkout@v7。
- SourceCheck run [47008558102](https://github.com/m5stack/M5Unified/actions/runs/47008558102)：
  `success`（本就用 v7）。
- 汇总：36/36 项检查 success，PR `MERGEABLE` / `CLEAN`。

## 4. 影响面与回滚

- 影响面：只有 CI 检出步骤的实现版本；构建产物、编译参数、矩阵行均未变，且 SourceCheck
  早已在用同一个 v7。
- 回滚：三处 `@v7` 改回 `@v4` 即恢复；无数据、配置或运行时副作用。

## 5. 结论

无阻塞，建议合并。未执行项只有 `PushESPComponent.yml` 的 tag 发布路径；`wecom-digest-forward.yml`
的 `github-script@v7` 建议在同步源仓库升级到 v8。

## 6. 边界

- 无实机或虚拟设备验证：改动是 workflow YAML，没有固件/设备运行时行为，可执行验证就是上述
  上游 CI 运行。
- 未验证合并后首次 tag push 时 `PushESPComponent.yml` 的实际执行。
- 未审查 `espressif/upload-components-ci-action@v1` 的运行时（不在本 PR 范围）。

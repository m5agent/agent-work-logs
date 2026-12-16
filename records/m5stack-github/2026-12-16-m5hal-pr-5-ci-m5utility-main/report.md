# m5stack/M5HAL PR #5 CI 跟踪 M5Utility main 复核报告

## 背景

- 来源：<https://github.com/m5stack/M5HAL/pull/5>，作者 ainyan03，OPEN，无既有评论/评审；
  条目为英文，回复使用英文。
- PR 是 #4 评审的 follow-up，目标是解决 #4 的两项非阻塞建议：
  1. `.upstream-sync.json` 的 `upstream_head_sha` 记录公开可解析的 LovyanHAL commit；
  2. 新增 CI workflow 统一跟踪 `M5Utility` `main`，移除同 owner fork 的 `develop` 查找。
- PR head `b249e98d2f8efadd5bc01604107261b7315f60a4`（单个 commit），base
  `v2 @ 4c4ba332e927e08a646c549ec5616439171aabad`；6 个文件，+14 / -50，无库源码改动。
- 目标：只读复核并发布一条英文回复；不改代码、不 push 上游、不关闭 PR。

## 结论

- 状态：`PASS`（code-level verification + PR/fork CI 同 head 观察；`hardware validation` 与
  `virtual-device validation` 均为 `NOT RUN`）。
- 未发现阻塞问题；#4 的两项非阻塞建议均已落实，且与 PR 正文描述一致。

## 逐项核查

### 1. M5Utility 分支统一与 fork 查找移除

- 改动文件与内容：
  - `build-check-idf.yml`、`build-check-pio.yml`、`build-check-examples.yml`、
    `build-check-spresense.yml`：检出 `m5stack/M5Utility` `main`，删除按
    `github.repository_owner` 判断同 owner fork `develop` 的步骤；
  - `fuzz.yml`：检出 `ref: develop` 改为 `ref: main`；
  - `.github/workflows` 内已无 `github.repository_owner` / `git ls-remote` 残留。
- 分支事实（`git ls-remote` 实测）：`m5stack/M5Utility` `main` = `336195d0`（0.3.1），
  `develop` = `6c25769c`（0.3.2），两者内容不同；作者 fork `ainyan03/M5Utility`
  `main` = `301a6b5c`、`develop` = `a2cb92e4`，与上游不同（fork 分支会滞后）。
- 一致性：`idf_component.yml` 已声明 `version: main`；`native-build-check.yml` 已检出
  `m5stack/M5Utility` `ref: main`。本次对齐后 5 个 workflow 与 manifest 一致。
- `m5uu-v0-consumer-check.yml` 与 `test/pio_m5uu_v0_consumer/pins.env` 相对 base 无 diff，
  仍固定 `M5UTILITY_COMMIT=6c25769c...`，与正文“保留固定版本以测试与 M5UnitUnified 的固定组合”一致。
- 既存 `doxygen-gh-pages.yml:21` 仍引用 `m5stack/M5Utility/.github/actions/doxygen@develop`；
  该 workflow 仅 `workflow_dispatch`，release 触发已注释，且不在本次改动范围，不构成阻塞项。

### 2. 同步清单与上游文件

- `.upstream-sync.json` 仅 `upstream_head_sha` 从
  `e1c1f921d08aa76124de1e35711f2d4a857870bc` 改为
  `5cc2da91cccc3d2b0e85d68accc0177476d550be`。
- GitHub API 查询：`lovyan03/LovyanHAL` 的 `5cc2da9` 存在（2026-12-15T05:35:48Z，
  merge `ainyan03/v2`，`fix(i2c): guard GCC-only __atomic_load_n in SlaveRegMapAccessor for MSVC`）；
  `e1c1f921...` 在 `lovyan03/LovyanHAL` 与 `ainyan03/LovyanHAL` 均返回 HTTP 422。
- 在本地 `lovyan03/LovyanHAL` `develop @ 5cc2da9` 克隆上对比 PR head：`src/lhal/`、
  `impl/lhal/`、`src/lhal_if/` 共 274 个文件逐字节一致（diff 0 项）；`.upstream-sync.json`
  内 8 个 `frozen_abi_sha256` 与 PR head 文件 SHA256 全部匹配。
- PR diff 中 274 个同步文件均未改动，因此同步内容相对 base 不变。

## 执行环境与命令

- macOS host，临时克隆 `m5stack/M5HAL` 并检出 `pull/5/head`；上游对照使用既有
  `lovyan03/LovyanHAL` `develop @ 5cc2da9` 克隆。
- 核查命令：
  - `gh pr view 5 --repo m5stack/M5HAL --json ...`（元数据、正文、评论、状态）；
    `gh pr diff 5 --repo m5stack/M5HAL`；
  - `git diff origin/v2...HEAD --stat` / `--name-only` / `--numstat`；
  - `ruby -ryaml -e 'Dir[".github/workflows/*.yml"].each{...}'` 解析全部 workflow YAML；
  - `git ls-remote https://github.com/m5stack/M5Utility.git refs/heads/main refs/heads/develop`；
  - `diff -rq` 对比 274 个同步文件；`hashlib.sha256` 校验 8 个冻结 ABI 哈希；
  - `gh api repos/lovyan03/LovyanHAL/commits/<sha>` 与 HTTP 状态检查旧 SHA。

## CI 观察（同 head）

### 作者 fork `ainyan03/M5HAL`（2026-12-15T10:01Z）

- `build-check-idf`：success（23/23 job 成功）；日志确认检出
  `repository: m5stack/M5Utility`、`ref: main` → `336195d0f9466332552b337b94cab72f83c8d2ca`。
- `build-check-pio`：success（含 `coexistence checks`、`build test (API surface verification)`、
  `ESP-IDF 5/6 checks`、`arduino checks`、`multi-platform arduino checks`、`native checks`、
  `remote harness build`）；日志确认 M5Utility main → `336195d0`。
- `build-check-spresense`：success。
- `fuzz`：success。
- `M5UnitUnified v0 Consumer Check`：success。
- `Config Macro Catalog Check`：success。
- `Arduino Lint Check`：手动 `workflow_dispatch` 运行 success。
- `build-check-examples`：该 head 无运行记录（workflow_dispatch 手动项，正文已声明未运行）。

### 上游 `m5stack/M5HAL` PR #5（2026-12-16T00:30Z 起）

- PR 触发的 workflow：`build-check-idf`、`build-check-pio`、`build-check-spresense`、`fuzz`、
  `M5UnitUnified v0 Consumer Check`、`Arduino Lint Check`、`Config Macro Catalog Check`
  全部 `completed / success`；`gh pr checks` 36 项全部 `SUCCESS`。
- `build-check-idf` 23 个 matrix job 全部 success；`build-check-pio` 8 个汇总 job 全部 success。
- `Forward events to WeCom digest`（`pull_request_target`）为 `startup_failure`，是仓库既有
  workflow，与本 PR 改动无关（与 #4 观察一致）。
- `build-check-examples` 仍为手动 workflow，未在 PR 触发，保持 `NOT RUN`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| code-level verification | PASS | diff 仅 6 个配置/清单文件；workflow 引用与依赖分支逐项核对；YAML 可解析；旧/新 SHA 可解析性核实 |
| 上游同步一致性 | PASS | 274/274 文件与 LovyanHAL `develop @ 5cc2da9` 逐字节一致；8/8 冻结 ABI 哈希匹配 |
| PR CI / fork CI（观察） | PASS | 同 head：PR 36 项检查全部 SUCCESS；fork 7 个 workflow success（`build-check-examples` 除外，未运行） |
| host-level test | NOT RUN | 本 PR 无源码改动，无需重新执行主机单测；CI 运行观察不等同于本机执行 |
| virtual-device validation | NOT RUN | CI 配置/清单改动无固件或运行时路径；本机 Device Service 设备 profile 面向固件运行时，不适用 |
| hardware validation | NOT RUN | 无硬件相关改动或运行时行为 |

## 未覆盖项与限制

- 未在本地执行 ESP-IDF / PlatformIO / SPRESENSE / fuzz 构建或测试；相关结果均来自同一 head 的
  PR CI 与作者 fork CI 的直接观察，不描述为本机执行结果。
- `build-check-examples` 为手动 workflow，未运行；本记录只确认其 checkout 配置已改为
  `m5stack/M5Utility@main` 且 YAML 可解析。
- 未运行实体硬件和虚拟设备：本 PR 仅改 GitHub Actions 配置与 `.upstream-sync.json`，
  没有固件镜像、可导入固件或库运行时行为需要设备验证。
- 作者正文中的 fork CI 声明已通过 GitHub Actions API 与日志核实；未对 PR 分支代码做额外功能评审
  （本 PR 不改库源码）。

## 风险与回滚

- 只读评审，未修改 PR、未 push、未关闭条目。
- 回滚风险低：若新分支引用有问题，可把 5 个 workflow 的 `ref: main` 改回原 `develop` 或恢复 fork
  查找；但会重新引入 #4 指出的 CI 依赖版本与 manifest 不一致问题。

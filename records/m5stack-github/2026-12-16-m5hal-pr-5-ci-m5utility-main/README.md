# m5stack/M5HAL #5: CI 跟踪 M5Utility main 与同步 commit 记录复核

- 日期：`2026-12-16`
- 结果：`PASS`（code-level verification + PR CI 观察；hardware / virtual-device validation `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/M5HAL/pull/5>（作者 ainyan03，OPEN，无既有评论）
- 源码版本：PR head `b249e98d2f8efadd5bc01604107261b7315f60a4`，base `v2 @ 4c4ba332e927e08a646c549ec5616439171aabad`；6 个文件，+14 / -50
- 环境：macOS host，只读 git/gh 检查；PR CI 与作者 fork CI 在同 head 上运行

## 结论

PR 是 #4 评审两项非阻塞建议的 follow-up，未改动库源码，两项均已正确解决，未发现阻塞问题：

1. `build-check-idf`、`build-check-pio`、`build-check-examples`、`build-check-spresense`、`fuzz`
   统一检出 `m5stack/M5Utility` 的 `main`（`336195d0`，与 `idf_component.yml`、
   `native-build-check.yml` 一致），并移除了优先同 owner fork 的 `develop` 查找；
   `m5uu-v0-consumer-check` 的固定 commit 保持不变。
2. `.upstream-sync.json` 的 `upstream_head_sha` 改为公开可解析的 `lovyan03/LovyanHAL`
   `develop` commit `5cc2da91cccc3d2b0e85d68accc0177476d550be`；旧 SHA `e1c1f921...`
   在 lovyan03/ainyan03 两个仓库均不可解析（HTTP 422）；274 个同步文件与 `5cc2da9`
   逐字节一致，8 个冻结 ABI 哈希匹配，同步文件内容相对 base 无变化。

## 关键证据

- 本地静态/代码级核查：workflow YAML 全部可解析；改动仅 6 个文件；`m5stack/M5Utility`
  `main` = `336195d0`、`develop` = `6c25769c` 均存在且内容不同；workflow 内已无
  `github.repository_owner` / `ls-remote` fork 查找残留。
- 作者 fork CI（同 head）：7 个 workflow 全部 success，其中 `build-check-idf` 23/23 子任务通过、
  `build-check-pio` 通过、`build-check-spresense`、`fuzz`、consumer、config-macro 与手动
  Arduino Lint 通过；日志确认检出 `m5stack/M5Utility` `ref: main` → `336195d0`。
  `build-check-examples` 为 `workflow_dispatch` 手动项，未运行。
- PR CI（同 head 最终状态）：36 项检查全部 SUCCESS，含 `build-check-idf` 全矩阵、
  `build-check-pio` 8 个汇总 job、`build-check-spresense`、`fuzz`、`M5UnitUnified v0 Consumer Check`、
  `Arduino Lint Check`、`Config Macro Catalog Check`；`Forward events to WeCom digest` 的
  `startup_failure` 是仓库既有 `pull_request_target` workflow，与本 PR 无关。
- `.upstream-sync.json` 对照：旧 SHA 在两个上游仓库均 422；`5cc2da9` 是 LovyanHAL `develop`
  当前 HEAD；274/274 文件一致。

## 文件

- `report.md`：完整评审记录
- `run.json`：结构化记录
- `evidence/`：PR 元数据与 diff、workflow/分支/同步核查、fork 与 PR CI 状态

## 未覆盖项

- `hardware validation`：`NOT RUN`，本 PR 只改 CI workflow 与同步清单，无固件/运行时路径。
- `virtual-device validation`：`NOT RUN`。本 PR 无固件或运行时行为可导入虚拟设备，本机 Device Service
  设备 profile 面向固件运行时，不适用于 GitHub Actions 配置改动。
- `build-check-examples`：`NOT RUN`（workflow_dispatch 手动 workflow，PR 与 fork 均未触发）。
- 本机未复跑 CI 构建矩阵；ESP-IDF/PlatformIO/SPRESENSE/fuzz 结果均来自同 head 的 PR CI 与 fork CI 观察。
- 另有既存 `doxygen-gh-pages.yml` 引用 `M5Utility/.github/actions/doxygen@develop`（手动触发且 release
  触发已注释），不在本 PR 改动范围。

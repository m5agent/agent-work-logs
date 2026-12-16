# m5stack/esphome-yaml #142 CI 条件构建与手动发布复核

- 日期：`2026-12-16`
- 结果：`PARTIAL`（host-level test：本地执行 PR head 的 CI 脚本，选定目标符合预期；Actions workflow 在 fork PR 上整体 skipped，实际 runner 执行 NOT RUN）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome-yaml/pull/142>
- 源码版本：`m5stack/esphome-yaml` @ `b09b0d1ed4e89ff97897c10df80428e64ce45c8a`（base），`parker-int64/esphome-yaml` @ `dab166ff9531427f8284f0e5d109c93a5d7167e9`（PR head）
- 环境：macOS arm64 主机；CPython 3.12.14 执行仓库自带 CI 脚本；未接硬件、未使用虚拟设备（仅改 CI，无运行时行为）

## 结论

PR 重写了 `.ci/scripts/firmware_ci.py` 的 changed-file 目标选择：按 YAML/C/C++ 本地引用、
GitHub main 自引用（`img/`、`sound/`、`components/`）和 target 表条目变更递归推导依赖，新增
`.ci/scripts/discover_targets.sh` 统一 PR/push 的 diff 范围并以三点点 diff 处理 PR fork 点，
workflow 新增 `publish` 手工开关并让 schedule 只做 `config` 校验。本地对 15 个合成变更场景执行
`discover` 脚本，选择结果均符合预期，脚本语法与 `py_compile` 通过。

非阻塞观察：

1. `.ci/scripts/discover_targets.sh` 不在 `SMOKE_PATHS`（`firmware_ci.py:54-58`）；仅改该脚本时
   firmware/examples 均选 0 个目标，与“CI pipeline 变更至少冒烟构建一个目标”的注释不一致，建议加入。
2. PR 顺带删除 `configs/.gitignore`，与 CI 主题无关，需确认是否有意。
3. 行为变化需确认：push 到 main 不再自动更新 draft release（仅 `workflow_dispatch` + `publish`
   才上传），schedule 从完整编译改为仅 `esphome config`。
4. fork PR 被 `prepare` job 的仓库守卫整体跳过，本 PR 的 Actions run 未执行任何步骤。

## 关键证据

- `evidence/selection-matrix.txt`：15 个合成变更场景的 firmware/examples 目标选择结果
- `evidence/pr-summary.txt`：PR 变更文件与提交头信息
- `evidence/script-checks.txt`：`bash -n` 与 `py_compile` 结果
- `evidence/discover-wrapper-pr.txt`、`discover-wrapper-zero-base.txt`、`discover-wrapper-requested.txt`：
  `discover_targets.sh` 的 PR diff、无可用 base 回退全量、requested 配置三种路径输出
- Actions run `49745785716` 及 PR checks 全部 skipped（fork PR）

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：本地执行输出与 PR 变更摘要
- `patches/`：不适用（只读复核，未修改 PR）
- `code/`：不适用（直接用仓库脚本与合成提交复现）

## 未覆盖项

- GitHub Actions 实际执行 NOT RUN：fork PR 被 `prepare` 的 `head.repo.full_name == github.repository`
  守卫跳过；自托管 runner、docker pull、artifact 上传、release 上传均未在真实 runner 上验证。
- 未执行任何固件编译/config（本次仅评审 CI 脚本选择逻辑）。
- 未合并、未 push、未关闭条目；只发一条英文评论。

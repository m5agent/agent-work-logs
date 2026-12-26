# m5stack/esphome #13: Unit Roller485 editable PID controls review

- 日期：`2026-12-26`
- 结果：`FAIL`（code-level verification：目标分支 `m5-dev` 上 `number` / `button` 平台无法加载，配置校验与组件构建被阻塞；host 单测、虚拟设备与实机 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome/pull/13>（作者 allen1279960730，OPEN，无既有评论）
- 源码版本：PR head `386344518192be75120c8660d9893ff173325fcd`，base `m5-dev @ e373ddcfe19e00bdc3915162489988971fc1f1ae`；10 个文件，+464 / -50
- 环境：ESPHome 2026.11.0-dev（PR checkout，Python 3.13 venv），PR base `m5-dev @ e373ddcfe19e00bdc3915162489988971fc1f1ae`

## 结论

存在阻塞性缺陷：PR 使用了目标分支不存在的 `number.ApplyNumber` 与 `button.ApplyButton`，
且 `to_code` 中的 `apply=` / `None` setter 与新 `SubEntities.__call__` 签名不匹配。结果是
`m5_unit_roller485.number` 和 `m5_unit_roller485.button` 在导入阶段即失败，任何使用 PID
number 或 `restore_pid` 按钮的配置都会报 `Platform not found`；CI 的 C++ 单测与
memory-impact 构建也以同一错误失败。仅 hub + `pid_result` text sensor 能通过配置校验。

## 关键证据

- 配置校验：`number` 平台报 `AttributeError: module 'esphome.components.number' has no attribute 'ApplyNumber'`；`button` 平台报同类 `ApplyButton` 错误；仅 hub + text sensor 配置有效。
- CI（run 51914237539）：`Run C++ unit tests`（job 160506666960）exit 2、`Build PR branch for memory impact`（job 160506667054）exit 1，均命中同一 `ApplyNumber` 导入错误。
- 目标分支 API：`esphome/components/number/__init__.py` 与 `button/__init__.py` 均无 `ApplyNumber` / `ApplyButton`；`SubEntities.__call__(key, setter, *args, **kwargs)` 要求显式 setter，`number.new_number` / `button.new_button` 不接受 `apply=`。
- 修复方向：沿用本组件已有的 C++ 子类模式（`M5UnitRoller485Number` / `M5UnitRoller485ResetStallButton`），为 PID 参数与 restore 按钮增加对应子类（`control()` / `press_action()` 调用 `write_pid` / `restore_pid`），并按目标分支的 `sub_numbers` / `sub_buttons` 签名调整 `to_code`。

## 文件

- `report.md`：完整评审记录
- `run.json`：结构化记录
- `evidence/ci-failures.txt`：CI 失败摘要
- `evidence/local-repro.txt`：本地配置校验与 API 复核摘要
- `code/README.md`：本地复现说明

## 未覆盖项

- 虚拟设备验证 `NOT RUN`：组件在目标分支上无法通过配置校验，无法构建包含新实体的固件；没有 Roller485 外设模型/可运行固件路径可继续。
- 硬件验证 `NOT RUN`：本机无实体 Unit Roller485，PID 写入、安全条件、部分恢复失败路径和 Flash 持久化未在实机或虚拟设备上执行。
- PR 正文声称的 21 个 host 单测与 5 个 YAML 代码生成，作者环境（ESPHome 2026.12.1）与本仓库 `m5-dev` base（2026.11.0-dev）不同，本机在目标分支上未能编译其 C++ 单测。

## Follow-up 2026-12-26 (PR head `fdab70de76e325af5ebfc569a3e329e5d62ef48c`)

- 结果：`PARTIAL`（先前阻塞项已解除；配置校验与 CI 组件构建/C++ 单测通过，虚拟设备与实机 `NOT RUN`）
- 作者新提交 `fdab70d` 将 `ApplyNumber` / `ApplyButton` 替换为组件自有 C++ 子类，并改用目标分支的 `number.sub_numbers` / `button.new_button` 签名。
- 本地在目标 base `e373ddcf` 的 PR checkout 上复跑：含 `speed_ki` + `restore_pid` + `pid_result` 的完整配置与仅 `restore_pid` 配置均 `esphome config` exit 0。
- CI run `51918306867`：`Run C++ unit tests` 通过（39 tests passed），全部 clang-tidy 通过，`Build PR branch for memory impact` 通过；`Test components batch (m5_unit_roller485)` 的校验 3/3 与编译均成功，仅末尾 `ccache: command not found` 失败；其余失败 job 日志中无 `m5_unit_roller485` 相关报错。
- 仍未覆盖：虚拟设备验证（无 Roller485 虚拟外设路径）与硬件验证（本机无实机 Unit Roller485）；PID 写入/回读、安全互锁与部分恢复行为尚未在运行时验证。
- 证据：`evidence/followup-fdab70d.txt`

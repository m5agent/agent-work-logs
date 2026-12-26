# m5stack/esphome #14: Unit RollerCAN I2C component with PID controls review

- 日期：`2026-12-26`
- 结果：`FAIL`（code-level verification：目标分支 `m5-dev` 缺少 `number.ApplyNumber` /
  `button.ApplyButton` / `apply=` 子实体写法与 `put_le32`；number/button 平台无法加载，
  组件 C++ 编译失败；host 单测、虚拟设备与实机 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome/pull/14>（作者 allen1279960730，OPEN，无既有评论）
- 源码版本：PR head `de2b39d3bece9d0399162826ead05eac9673bb0b`，base `m5-dev @ e373ddcfe19e00bdc3915162489988971fc1f1ae`；27 个文件，+1709 / -0
- 环境：ESPHome 2026.11.0-dev（PR checkout，Python 3.12 venv），PR base `m5-dev @ e373ddcfe19e00bdc3915162489988971fc1f1ae`

## 结论

存在阻塞性缺陷，当前不能合入目标分支：

1. **Python 平台 API 与目标分支不兼容。**
   - `esphome/components/m5_unit_rollercan/number/__init__.py:55` 使用 `number.ApplyNumber`，
     目标分支 `esphome/components/number/__init__.py` 没有该对象。
   - `esphome/components/m5_unit_rollercan/button/__init__.py:23` 使用 `button.ApplyButton`，
     目标分支 `esphome/components/button/__init__.py` 没有该对象。
   - `number/__init__.py:95` 的 `apply=f"write_pid({register}, value)"` 与
     `button/__init__.py:39` 的 `buttons(CONF_RESTORE_PID, None, apply="restore_pid()")`
     不符合目标分支 `SubEntities.__call__(key, setter, *args, **kwargs)` 签名；
     `number.new_number` / `button.new_button` 不接受 `apply=`。
   - 影响：任何使用 `number.platform: m5_unit_rollercan` 或
     `button.platform: m5_unit_rollercan` 的 YAML 在加载平台时即失败，报
     `Platform not found`；`script/cpp_unit_test.py` 在平台加载阶段失败，组件构建也
     在配置阶段失败。

2. **C++ 编译缺少基础辅助函数。**
   - `esphome/components/m5_unit_rollercan/m5_unit_rollercan.cpp:307`、
     `:321-323` 调用 `put_le32`，目标分支 `esphome/core/helpers.h` 只有
     `encode_value_le()`，没有 `put_le32()`。
   - 不含 number/button 平台的最小探针固件（CoreS3 + esp32-idf）编译到
     `m5_unit_rollercan.cpp` 时失败：`'put_le32' was not declared in this scope`。
   - 影响：即使绕过 Python 平台问题，组件仍无法在目标分支上编译。

PR 正文说明作者在 ESPHome 2026.12.1 上验证，而本仓库 `m5-dev` base 为
`2026.11.0-dev`，缺少上述较新的通用 Apply 实体 API 与 `put_le32`。CI run
<https://github.com/m5stack/esphome/actions/runs/51914279917> 中
`Test components batch (m5_unit_rollercan)`、`Run C++ unit tests`、
`Build PR branch for memory impact` 等检查失败；本地复现确认了同样错误。

## 修复建议

- 删除对 `number.ApplyNumber` / `button.ApplyButton` 和 `apply=` 的依赖：沿用本仓库现有
  组件模式，为 PID 参数和 `restore_pid` 定义 C++ 子类（number 在 `control()` 调用
  `write_pid(reg, value)`，button 在 `press_action()` 调用 `restore_pid()`），并按目标分支
  `number.sub_numbers` / `button.sub_buttons` 的现有签名生成代码；或先把目标分支同步到
  包含通用 Apply 实体 API 的上游版本。
- 将 `put_le32` 替换为目标分支已有辅助函数（如 `encode_value_le` 或本地手写小端写入），
  或在 PR 中仅依赖 `m5-dev` 已存在的 API。
- 修复后在 `m5-dev` 上重跑 `script/cpp_unit_test.py m5_unit_rollercan`、
  `script/test_build_components.py -c m5_unit_rollercan -t esp32-idf` 与 `esphome config`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| config | FAIL | number / button 平台导入即失败，`Platform not found` |
| build | FAIL | 最小探针固件在 `m5_unit_rollercan.cpp` 报未声明 `put_le32` |
| host tests | FAIL（构建受阻） | `script/cpp_unit_test.py` 因平台导入失败未进入 C++ 编译 |
| virtual-device validation | NOT RUN | Device Service 存在 `rollercan` 模型（U188，I2C 0x64），但探针固件编译失败，无法创建会话；未确认虚拟设备可运行 |
| hardware validation | NOT RUN | 本机无实体 Unit RollerCAN |

## 未覆盖项

- 未验证 PID 写入/回读、安全条件检查、部分恢复失败路径、寄存器缩放与 LED/IPC 行为。
- 未验证电机转动、带载稳定性、堵转、温升、LED 光学、CAN 帧层与电气特性。
- 未验证 Flash 持久化（组件设计不写 `0xF0`，需实机确认）。
- 只读评审：未修改 PR、未 push 作者分支、未关闭 PR。
- 已发英文评论：<https://github.com/m5stack/esphome/pull/14#issuecomment-8087567341>

## 文件

- `report.md`：完整评审记录
- `run.json`：结构化记录
- `evidence/local-repro.txt`：本地配置校验、组件构建与编译复现
- `evidence/ci-failures.txt`：GitHub Actions 失败摘要
- `code/README.md`：复现命令说明


## Follow-up 2026-12-26 (PR head `be70ff7130284ebeb97d9f8bece56f4dd4db605b`)

- 结果：`PASS`（先前两项阻塞已解除；配置校验、host C++ 单测、CI 组件构建与 CoreS3 + RollerCAN 虚拟设备运行验证均通过；硬件验证 `NOT RUN`）
- 作者提交 `72c02d2` / `be70ff7` 将 `ApplyNumber` / `ApplyButton` 与 `apply=` 替换为组件自有实体子类
  `M5UnitRollerCANPIDNumber` / `M5UnitRollerCANRestorePIDButton`，并用本地 `encode_pid_value()` 显式小端写入替代
  `put_le32`；button 单测移到 `tests/components/m5_unit_rollercan/button/`。
- 本地目标 base `e373ddcf` 复跑：含 number/button/text_sensor 的完整配置 `esphome config` exit 0；
  `script/cpp_unit_test.py m5_unit_rollercan` 41 tests / 8 suites 全部通过；CoreS3 esp32-idf 探针固件编译 exit 0。
- 虚拟设备验证：CoreS3 esp32sim 挂载虚拟 Unit RollerCAN（U188，I2C 0x64，PORT.A），固件启动后
  `Status Standby (system status 0, error code 0)`，目标速度/位置/电流/模式/堵转/LED/电机写入均返回 1，
  `write_pid` 与 `restore_pid` 的 12 字节回读校验通过，串口输出 `PID_RESULT_STATE=Light-load PID verified`；
  会话以 `purge=0` 停止并保留历史。固件 SHA256 `a47ea08a...`，会话 ID SHA256 `38e1aeb0...`。
- CI run `51918318245`：`Run C++ unit tests`、全部 clang-tidy、`Build PR branch for memory impact` 通过；
  `Test components batch (m5_unit_rollercan)` 校验与编译 3/3 通过，仅末尾 `ccache: command not found` 失败；
  其余失败 job 已核对为工作流配置/既有组件问题，日志中无 `m5_unit_rollercan` 报错。
- 仍未覆盖：实体 Unit RollerCAN 硬件验证，以及电机转动、带载稳定性、堵转/温升、LED 光学、CAN 传输与 Flash 持久化；
  虚拟模型仅覆盖 I2C 0x64 挂载。PR 正文中的 esphome.io 文档仍未提交。
- 证据：`evidence/followup-be70ff7.txt`

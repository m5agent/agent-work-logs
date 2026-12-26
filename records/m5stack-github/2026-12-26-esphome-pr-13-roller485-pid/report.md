# m5stack/esphome PR #13 Unit Roller485 PID 控件评审报告

## 背景

- 来源：<https://github.com/m5stack/esphome/pull/13>，作者 allen1279960730，
  PR head `386344518192be75120c8660d9893ff173325fcd`，base `m5-dev @ e373ddcfe19e00bdc3915162489988971fc1f1ae`。
- 需求：为现有 `m5_unit_roller485` 组件增加 speed/position PID 的 Kp/Ki/Kd number 实体、
  `restore_pid` 按钮和 `pid_result` text sensor，并在写入后回读 12 字节 PID 组校验。
- 目标：只读评审；按硬件 > 虚拟设备 > host > code 证据优先级验证，只发一条与英文正文
  同语言的回复，不关闭 PR、不 push、不修改他人仓库。

## 结论

- 状态：`FAIL`（code-level verification；host 单测、虚拟设备与实机 `NOT RUN`）。
- 阻塞缺陷：
  1. `esphome/components/m5_unit_roller485/number/__init__.py:55` 使用 `number.ApplyNumber`；
     目标分支 `m5-dev @ e373ddc` 的 `esphome/components/number` 没有 `ApplyNumber`。
  2. `esphome/components/m5_unit_roller485/button/__init__.py:23` 使用 `button.ApplyButton`；
     目标分支 `esphome/components/button` 没有 `ApplyButton`。
  3. 两个平台的 `to_code` 还使用了目标分支不支持的写法：`number/__init__.py:95` 的
     `apply=f"write_pid({register}, value)"` 与 `button/__init__.py:39` 的
     `buttons(CONF_RESTORE_PID, None, apply="restore_pid()")`。目标分支的
     `SubEntities.__call__(key, setter, *args, **kwargs)` 要求显式 setter，且
     `number.new_number` / `button.new_button` 不接受 `apply=` 参数。
- 影响：任何包含 `number.platform: m5_unit_roller485`（包括已有 target number）或
  `button.platform: m5_unit_roller485` 的 YAML 在加载平台时失败，报
  `Platform not found`；CI 的 C++ 单测和 memory-impact 构建因此无法进行。
- 与基础分支的 API 差异：PR 正文说明作者使用上游 ESPHome 2026.12.1 构建，而本仓库
  `m5-dev` base 版本为 `2026.11.0-dev`，尚无上述通用 Apply 实体 API。

## 证据

### 本地复现（目标分支）

- 环境：ESPHome 2026.11.0-dev（checkout PR head），Python 3.13 虚拟环境。
- `number` 测试配置（仅 `speed_ki`）：
  `AttributeError: module 'esphome.components.number' has no attribute 'ApplyNumber'`，
  `Platform not found: 'number.m5_unit_roller485'`，exit 2。
- `button` 测试配置（仅 `restore_pid`）：
  `AttributeError: module 'esphome.components.button' has no attribute 'ApplyButton'`，
  `Platform not found: 'button.m5_unit_roller485'`，exit 2。
- 仅 hub + `status` / `pid_result` text sensor 的配置：`INFO Configuration is valid!`，exit 0。
- API 复核：目标分支 `number/__init__.py` 无 `ApplyNumber`，`button/__init__.py` 无
  `ApplyButton`；`SubEntities.__call__` 位于 `esphome/core/entity_helpers.py:483`。

### 上游 CI

- run <https://github.com/m5stack/esphome/actions/runs/51914237539>：
  - `Run C++ unit tests`（job 160506666960）：`AttributeError: ... ApplyNumber`，
    `Error compiling unit tests ... 'NoneType' object has no attribute 'to_code'`，exit 2。
  - `Build PR branch for memory impact`（job 160506667054）：
    `AttributeError: ... ApplyNumber`，`Platform not found: 'number.m5_unit_roller485'`，exit 1。
  - `Run script/ci-custom` 的失败来自 base 中多个既有组件（908 条 lint 报错，含
    `sths34pf80` 等），`External component comment` / `label` 因工作流缺少 Secrets 失败，
    均不作为 PR 缺陷归因。

### 修复建议

- 按本组件现有模式定义 C++ 子类：
  - number：类似 `M5UnitRoller485Number`，在 `control(float value)` 中调用
    `parent_->write_pid(reg_, value)`，用 `number.number_schema(...)` 与
    `number.sub_numbers(config, parent=hub)`，按 `numbers(key, setter, register, min_value=..., max_value=..., step=...)` 调用。
  - button：类似 `M5UnitRoller485ResetStallButton`，在 `press_action()` 中调用
    `parent_->restore_pid()`，用 `button.button_schema(...)` 与
    `button.new_button(conf)` + `cg.register_parented(...)`。
- 删除 `number.ApplyNumber` / `button.ApplyButton` 和 `apply=` 写法，或先同步上游对应
  ESPHome 版本后再使用通用 Apply 实体。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| config | FAIL | number / button 平台导入即失败，配置校验 `Platform not found` |
| build | NOT RUN | 组件配置被阻塞，无法进入组件编译 |
| host tests | FAIL（构建受阻） | `script/cpp_unit_test.py` 因 Python 平台导入失败未进入 C++ 编译 |
| virtual-device validation | NOT RUN | 无法生成含新实体的固件；未进行设备会话 |
| hardware validation | NOT RUN | 本机无实体 Unit Roller485 |

## 未覆盖与风险

- 仅完成源码/配置校验与 CI 失败核对，未验证 PID 写入、回读、部分恢复失败路径。
- 修复 API 后仍需在目标分支复跑 PR 自带 C++ 单测、组件构建与配置校验，再按需进行
  CoreS3/虚拟设备验证；PID 实际控制效果与 Flash 持久化仍需实机验证。
- 只读评审，无代码修改、无仓库改动、无 push。

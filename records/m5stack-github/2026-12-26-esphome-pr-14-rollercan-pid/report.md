# m5stack/esphome PR #14 Unit RollerCAN I2C 组件评审报告

## 1. 目标与背景

PR #14 为 m5stack/esphome 新增 `m5_unit_rollercan` ESPHome 组件，面向 Unit RollerCAN
（U188，I2C 0x64）提供电机开关、四种模式、速度/位置/电流目标、最大电流限制、堵转保护与
复位、RGB LED、状态/读数传感器，以及可选的速度/位置 PID Kp/Ki/Kd number 实体、
`restore_pid` 按钮和 `pid_result` text sensor。

- PR：<https://github.com/m5stack/esphome/pull/14>，作者 allen1279960730（外部用户）
- 状态：OPEN；处理时无既有评论，m5agent 未回复过；英文条目
- Head：`de2b39d3bece9d0399162826ead05eac9673bb0b`
- Base：`m5-dev @ e373ddcfe19e00bdc3915162489988971fc1f1ae`
- 变更：27 个文件，+1709 / -0
- 本轮为只读评审：未关闭 PR、未 push 作者分支、未修改作者仓库
- 已发布英文评论：<https://github.com/m5stack/esphome/pull/14#issuecomment-8087567341>

## 2. 结论

**FAIL — 存在两个独立的阻塞性构建缺陷，当前 PR 无法在目标分支上配置或编译。**

1. **Python 平台 API 与目标分支不兼容。**
   - `esphome/components/m5_unit_rollercan/number/__init__.py:55` 使用 `number.ApplyNumber`，
     但 base `esphome/components/number/__init__.py` 没有该对象。
   - `esphome/components/m5_unit_rollercan/button/__init__.py:23` 使用 `button.ApplyButton`，
     但 base `esphome/components/button/__init__.py` 没有该对象。
   - `number/__init__.py:95` 的 `apply=f"write_pid({register}, value)"` 与
     `button/__init__.py:39` 的 `buttons(CONF_RESTORE_PID, None, apply="restore_pid()")`
     不符合 base 的 `SubEntities.__call__(key, setter, *args, **kwargs)` 用法；
     base 的 `number.new_number` / `button.new_button` 不接受 `apply=`。
   - 任何使用 number 或 button 平台的配置都会在平台加载时报 `Platform not found`，
     host 单测与组件构建在配置/加载阶段即失败。

2. **C++ 编译缺少 `put_le32`。**
   - `esphome/components/m5_unit_rollercan/m5_unit_rollercan.cpp:307`、`:321-323`
     使用 `put_le32`，但 base `esphome/core/helpers.h` 只有 `encode_value_le`
     （line 1039），没有 `put_le32`。
   - 即使配置避开 number/button 平台，CoreS3 + esp32-idf 最小探针固件仍在
     `m5_unit_rollercan.cpp` 编译失败：`'put_le32' was not declared in this scope`。

PR 正文自述在 ESPHome 2026.12.1 上构建/测试，而目标仓库 `m5-dev` base 为
`2026.11.0-dev`，缺少这些较新的 API。CI run 51914279917 中
`Test components batch (m5_unit_rollercan)`、`Run C++ unit tests`、
`Build PR branch for memory impact` 等失败。

## 3. 证据等级

**code-level verification**（配置校验、Python/C++ API 复核、host 单测入口、组件构建入口与
esp32-idf 编译失败）。未使用虚拟机验证的原因：目标分支上组件无法通过配置校验，且最小
探针固件在 C++ 编译阶段因 `put_le32` 未声明失败，无法生成可导入的镜像；Device Service
实时设备/外设目录中存在 `rollercan` 模型（U188，I2C 0x64），并非缺少 profile。
NOT RUN：硬件验证、虚拟设备运行、PID 运行时行为与持久化。

## 4. 复现步骤与命令

环境：ESPHome `2026.11.0-dev`（PR head 检出），Python 3.12 venv，macOS arm64。

```bash
# 1) 配置校验：PID number 平台
PYTHONPATH=. python -m esphome config pid-number.yaml
# -> AttributeError: module 'esphome.components.number' has no attribute 'ApplyNumber'
# -> Platform not found: 'number.m5_unit_rollercan' (exit 2)

# 2) 配置校验：restore_pid button 平台
PYTHONPATH=. python -m esphome config pid-button.yaml
# -> AttributeError: module 'esphome.components.button' has no attribute 'ApplyButton'
# -> Platform not found: 'button.m5_unit_rollercan' (exit 2)

# 3) host C++ 单测
script/cpp_unit_test.py m5_unit_rollercan
# -> 在平台加载阶段失败，未进入 C++ 编译

# 4) 组件构建
script/test_build_components.py -c m5_unit_rollercan -t esp32-idf
# -> FAILED（test-pid-only，exit 2，同上 ApplyNumber 错误）

# 5) 不含 number/button 平台的最小探针固件（coreS3 + esp32-idf）
PYTHONPATH=. python -m esphome compile rollercan-probe.yaml
# -> m5_unit_rollercan.cpp:307/321/322/323:
#    error: 'put_le32' was not declared in this scope
# -> ERROR ninja all size failed with exit code 1
```

源码位置：

- `esphome/components/m5_unit_rollercan/number/__init__.py:55`（`number.ApplyNumber`）、`:95`（`apply=`）
- `esphome/components/m5_unit_rollercan/button/__init__.py:23`（`button.ApplyButton`）、`:39`（`apply=`）
- `esphome/components/m5_unit_rollercan/m5_unit_rollercan.cpp:307,321-323`（`put_le32`）
- 目标 base：`esphome/components/number/__init__.py`、`esphome/components/button/__init__.py`、
  `esphome/core/helpers.h:1039`、`esphome/core/entity_helpers.py:483`

## 5. 与厂商协议核对（静态）

- `M5Unit-RollerCAN-Internal-FW`（V3/V4 源码与 V3.1 I2C 协议文档）和
  `M5Unit-Roller` 库中，0x00/0x01/0x0B/0x0C/0x0D/0x0F/0x12/0x20/0x30-0x33/
  0x34/0x38/0x3C/0x40/0x50/0x60/0x70-0x7B/0x80/0x90/0xB0/0xC0/0xFE 的地址和缩放与组件一致；
  PID Kp/Kd 除 1e5、Ki 除 1e7 的换算与组件 `pid_scale()` 一致；restore 默认值
  15/0.01/400 与 15/0.000003/400 与固件 `speed_pid_int` / `pos_pid_int` 初始化一致。
- 固件源码的 I2C 读取 PID 返回当前选中组，写入落在 `speed_pid_int` / `pos_pid_int`
  并在 `speed_pid_index==0` / `pos_pid_index==0` 时应用，与 PR 要求 Unit 菜单选择
  User-Def 的说明一致。
- 注意：组件在 target base 上尚不能编译，以上仅为静态核对，未做运行时验证。

## 6. 修复建议

1. 移除 `number.ApplyNumber` / `button.ApplyButton` 和 `apply=` 写法，按本仓库现有模式定义
   C++ 子类：
   - number：类似 `M5UnitRoller485Number`，在 `control(float value)` 中调用
     `parent_->write_pid(reg_, value)`，用 `number.number_schema(...)` +
     `number.sub_numbers(config, parent=hub)` 生成。
   - button：类似 `M5UnitRoller485ResetStallButton`，在 `press_action()` 调用
     `parent_->restore_pid()`，用 `button.button_schema(...)` + `button.new_button(conf)` +
     `cg.register_parented(...)`。
   或者先将目标分支同步到包含通用 Apply 实体 API 的上游版本，再按新 API 提交。
2. 将 `put_le32` 替换为 base 可用的写法（如使用 `encode_value_le` 反向实现，或本地手动
   写入小端字节）。
3. 修复后在 `m5-dev` 上重跑 `script/cpp_unit_test.py m5_unit_rollercan`、
   `script/test_build_components.py -c m5_unit_rollercan -t esp32-idf` 和 `esphome config`，
   再做 CoreS3 + `rollercan` 虚拟设备验证。

## 7. 未覆盖项与风险

- 未验证 PID 写入、12 字节回读校验、安全条件（电机停止/待机/无故障）、部分恢复失败
  路径、单参数编辑保留其余系数等运行时行为。
- 未验证目标/读数缩放、LED、堵转复位、状态文本的实际 I2C 交互。
- 未验证电机转动、负载稳定性、堵转、温升、编码器、LED 光学、CAN 帧层与电气特性。
- 未验证 Flash 持久化（组件不写 0xF0，符合 PR 说明，但需实机确认）。
- 虚拟设备与硬件验证均 `NOT RUN`。


## Follow-up（2026-12-26，PR head `be70ff7130284ebeb97d9f8bece56f4dd4db605b`）

- 结论：先前两项阻塞（`ApplyNumber`/`ApplyButton`/`apply=` 与 `put_le32`）已在目标 base
  `m5-dev @ e373ddcf` 上解除；本次复核未发现新的组件级阻塞问题。证据等级为
  `virtual-device validation` + host 单测 + code-level verification + CI 日志核对。
- 代码核对：`number/__init__.py` 与 `button/__init__.py` 改用组件自有
  `M5UnitRollerCANPIDNumber` / `M5UnitRollerCANRestorePIDButton`，并按 base 的
  `sub_numbers` / `new_button` 签名接入；`m5_unit_rollercan.cpp` 用本地
  `encode_pid_value()` 显式写入 4 字节小端值，读回使用 `encode_value_le<uint32_t>`；
  button 单测位于 `tests/components/m5_unit_rollercan/button/` 并被官方 runner 发现。
- 本地验证（PR head checkout，Python 3.13 venv，ESPHome `2026.11.0-dev`）：
  - 完整配置（CoreS3 + esp32-idf + hub + PID number + restore/reset button + `pid_result`）
    `esphome config` exit 0，`INFO Configuration is valid!`。
  - `script/cpp_unit_test.py m5_unit_rollercan` exit 0：41 tests / 8 suites 全部通过。
  - CoreS3 esp32-idf 探针固件 `esphome compile` exit 0，生成 `firmware.factory.bin`
    （324496 字节，SHA256 `a47ea08a55b9977aa9cf504c59edee78aab2bae0fab8b4820f4a6400a2a72a58`）。
- 虚拟设备验证（Device Service esp32sim，CoreS3 + 虚拟 Unit RollerCAN U188，I2C 0x64，PORT.A）：
  - 固件 SHA256 `ed2caba7c99a178c26feab36766d3f29f80e590d99811f600f465d8117ce6348`，
    会话 ID SHA256 `38e1aeb0cc3c0037d7f07d7378c34b4adf92d1eaad21089e096ee8e0eff116a4`，
    会话以 `purge=0` 停止并保留历史。
  - 启动日志：`[D][m5_unit_rollercan]: Status Standby (system status 0, error code 0)`。
  - 探针写入：目标速度/位置/最大电流/位置环电流/电机开关/模式/堵转保护/LED 全部返回 1；
    `PID_SPEED=1`、`PID_RESTORE=1`（两者均经组件内 12 字节 PID 组回读校验），
    `PID_RESULT_STATE=Light-load PID verified`，最后 `DONE`。
  - esp32sim 的 Unit 状态只能通过 guest I2C 观测，以上证据为 guest 串口与组件回读校验结果；
    虚拟模型仅覆盖 I2C 0x64 挂载，不包含 CAN。
- CI run <https://github.com/m5stack/esphome/actions/runs/51918318245>：
  - `Run C++ unit tests`（job 160519579690）、全部 10 个 clang-tidy job、
    `Build PR branch for memory impact`（job 160519579688）均成功。
  - `Test components batch (m5_unit_rollercan)`（job 160519579749）的
    test / test-pid-only / test-restore-only 三组配置均通过校验与编译
    （`Test Summary: 3 passed, 0 failed`），仅末尾 `ccache -s` 报
    `ccache: command not found`（exit 127）。
  - 其余失败 job：label / External component comment 在 GitHub App 认证步骤因工作流输入为空失败；
    ci-custom / pylint / lint 报既有组件（`sths34pf80`、`m5ioe1`、`m5_unit_step16` 等）问题；
    pytest 的 `test_every_component_defines_its_domain` 缺失列表不含 `m5_unit_rollercan`；
    device-builder 为 `xiao_ble` manifest 不同步。这些失败日志检索 `m5_unit_rollercan` 均无命中。
  - macOS pytest job 在取证时仍排队。
- 未覆盖项：硬件验证 `NOT RUN`（本机无实体 Unit RollerCAN）；电机实际转动、带载稳定性、
  堵转/温升、LED 光学、CAN 帧层与电气特性、Flash 持久化均未验证；PR 正文中的 esphome.io
  文档仍未提交。证据见 `evidence/followup-be70ff7.txt`。

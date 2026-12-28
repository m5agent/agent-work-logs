# m5stack/esphome PR #17 Unit 8Angle 旋钮虚拟灯评审报告

## 1. 条目与范围

- PR：https://github.com/m5stack/esphome/pull/17
- 标题：[m5stack_8angle] Add knob-controlled virtual lights
- 作者：allen1279960730（外部用户，英文条目）
- 状态：OPEN、非 draft、mergeable、0 comments / 0 reviews；本轮为首次回复。
- base：`m5-dev @ e373ddcfe19e00bdc3915162489988971fc1f1ae`
- head：`33899011c468870c6a5b0b08a1208966fd8c192f`
- 变更：13 个文件，+667 / -16；在既有 `m5stack_8angle` 组件上增加 `virtual_lights` 控制器与 `type: virtual` 灯平台，补充测试与 CODEOWNERS。
- 来源关系：上游 `esphome/esphome#24382` 的移植；文档 PR `esphome/esphome.io#8480`。本评审针对 m5stack PR head。

## 2. 结论

功能与配置逻辑状态：`PASS`（`virtual-device validation` + `host-level test` + `code-level verification`；`hardware validation` `NOT RUN`）。

评审结果：`PARTIAL` / 需修复 1 项 CI 阻塞问题。运行时与构建验证通过，但本 PR 新增的 C++ 单元测试文件触发 `Run script/clang-tidy for ESP32 IDF` 失败：`virtual_lights.h` 将 `VirtualLights`、`AngleLight`、`VirtualLightState` 声明包在 `#ifdef USE_M5STACK_8ANGLE_VIRTUAL_LIGHTS` 内，而 clang-tidy 单独编译测试文件时未带该宏定义。建议在 `tests/components/m5stack_8angle/test_virtual_lights.cpp` 包含头文件前显式 `#define USE_M5STACK_8ANGLE_VIRTUAL_LIGHTS`（与 `tests/components/ble_device_base/test_scan_response_merger.cpp` 等现有测试一致）。

## 3. 协议与实现核对

| 项目 | Unit 模型 / 既有组件 | PR 实现 | 结果 |
| --- | --- | --- | --- |
| I2C 地址 | 0x43 | `i2c_device_schema(0x43)` 未变 | 一致 |
| ADC12 | 0x00..0x0F，8 x int16 小端 | `0x00 + (sample-1)*2`，`encode_uint16(data[1], data[0])` | 一致 |
| 拨动开关 | 0x20，0/1 | 采样前（sample 0）与八通道结束后（sample 9）各读一次，>1 判非法 | 一致 |
| RGB 寄存器 | 0x30..0x53，9 x RGBA | 虚拟模式不写；探针回读始终 `00000000` | 符合 PR 范围 |
| I2C 事务 | 选寄存器后 STOP 再读 | `write(&reg,1)` + `read(data,len)` | 符合既有约定 |
| 亮度换算 | 旋钮顺时针 ADC 减小 | `100 - (raw*100+2047)/4095` | 符合预期 |

行为逻辑：

- 每次主循环只读写一个寄存器；周期从 `cycle_start_ms_` 计时；初始等待 5000 ms（与上游 PR #24382 相同），失败重试 1000 ms。
- 开关为 0 时调用 `disable_()` 并对全部通道 `enforce_off()`；关闭状态下的远程 `turn_on()` 经 `write_state()` 触发 `enforce_off()`，remote/current 均保持 off。
- `VirtualLightState` 在构造时注册 remote-values 与 target-reached 监听，淡出过程中开关关闭或通信失败可立即强制关闭。
- I2C 读取/校验失败设置 warning 并关闭全部虚拟灯，成功后清除 warning。
- 配置校验要求 `virtual_lights:` 至少有一个虚拟灯，虚拟模式独占该 hub（拒绝同 hub 的 RGB light、sensor、binary_sensor），通道 1..8 且同通道只能一个虚拟灯，`type: virtual` 必须开启父 hub 的 `virtual_lights:`。

## 4. 执行与证据

环境：macOS arm64；CPython 3.13.15；ESPHome 2026.11.0-dev；ESP-IDF 5.5.6。本机 Device Service 实时 `/api/v1/devices` 与 `/api/v1/units` 核对 `cores3` esp32sim 与 `8angle` Unit 模型（U154，0x43，port-a，SDA=GPIO2/SCL=GPIO1）。

命令与结果：

- `python -m esphome config`：探针配置通过；5 个负例均以预期错误信息失败（见 `evidence/03-config-validation.md`）。
- `script/test_build_components.py -e config -c m5stack_8angle -t esp32-idf / esp8266-ard / rp2040-ard`：各 `1 passed, 0 failed`。
- `script/cpp_unit_test.py m5stack_8angle`：2 tests passed（`TransactionsSwitchPriorityAndRecovery`、`EnforcesOffDuringFade`）。
- `ruff check`、`ruff format --check`、`script/ci-custom.py m5stack_8angle`、`clang-format --dry-run --Werror`：通过。
- `esphome compile code/angle8-cores3.yaml`：`Successfully compiled program`；`firmware.factory.bin` 320080 bytes，SHA256 `60ff5a61550fff24b887787bb2649cee69191f8a8451a6ab89e143e8f3e24be4`；导入 firmware_id `55a36a13b02059bd7c9cbbb927123f9c06fd5322eea7a9c9fc42260ecd4dad7c`。

### 虚拟设备运行

探针固件配置 8 路虚拟灯（channel 1..8，`restore_mode: ALWAYS_OFF`，`on_state` 记录亮度）、每 4s 直接回读 0x20/0x00/0x30 寄存器，并在 8s 发起 ch1 远程 `turn_on(brightness=0.37, transition=0)`。

| 会话 | 输入 fixture | 观测 |
| --- | --- | --- |
| ON | `switch-pressed=true`；ADC12 `[4095,3071,2048,1024,0,1365,2730,3412]` | 8 路发布 `0/0.250/0.500/0.750/1.000/0.670/0.330/0.170`（ch1 raw 4095 为 off）；远程 0.37 被接受并在物理输入不变时保持；RGB 回读 `00000000` |
| OFF | `switch-pressed=false`；同 ADC12 | 全部虚拟灯保持 off；远程 `turn_on(0.37)` 后 remote/current 仍 off；RGB 回读 `00000000` |

两组会话均记录 `M5Stack 8Angle virtual light mode`、`Address: 0x43` 与 `Update interval: 50 ms`。

## 5. 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 三目标组件 config runner 通过；CoreS3 ESP-IDF 完整固件编译通过 |
| transport | PASS | 虚拟 I2C 读写 0x00/0x20/0x30 成功，RGB 回读保持 0 |
| device_response | PASS | 开关 ON/OFF 状态与注入 fixture 一致 |
| data_behavior | PASS | 8 路亮度换算、开关优先拒绝远程开机、远程亮度保持均符合预期 |
| visual_or_physical | NOT RUN | 虚拟模型不含电位器机械/光学行为；无实体 Unit |
| host tests | PASS | C++ 单测 2 passed；ruff/ci-custom/clang-format 通过 |
| CI | PARTIAL | 组件批次编译 OK；PR 新增测试导致 ESP32-IDF clang-tidy 失败，需修复 |
| hardware validation | NOT RUN | 本机无 Unit 8Angle |

## 6. 验证边界

- `hardware validation` `NOT RUN`：无实体 Unit 8Angle；旋钮机械手感/线性度/零点、拨动开关消抖、I²C 实际波形、SK6812 光学与功耗均未验证。
- esp32sim 的 Unit 输入在会话创建时固定；未能注入实时旋钮/开关边沿或外部输入变化。
- 读取失败/恢复与非法开关/ADC 值分支无法通过虚拟 Unit fixture 注入，仅由 host C++ 单测覆盖。
- 本地未全量复跑 clang-tidy；阻塞项依据公开 CI 日志（run 52208797582）。
- 其它 CI 失败作业（pytest、lint、ci-custom、pylint、device-builder）日志中均无 `m5stack_8angle` 或 `virtual_lights` 引用，按 base/下游既有问题处理。

## 7. 风险与回滚

本 PR 为在既有组件内新增可选功能：默认 `type` 仍为 `rgb`，虚拟模式通过配置显式开启并强制独占 hub；上游已有对应功能与文档。若需回滚 PR，作者删除 `virtual_lights.*`、相关 schema/codegen 与测试改动即可；本评审只读，未关闭 PR、未 push、未修改作者分支，仅发布一条英文评论。

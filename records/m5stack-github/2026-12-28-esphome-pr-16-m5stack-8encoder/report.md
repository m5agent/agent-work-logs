# m5stack/esphome PR #16 Unit 8Encoder 评审报告

## 1. 条目与范围

- PR：https://github.com/m5stack/esphome/pull/16
- 标题：[m5stack_8encoder] Add M5Stack Unit 8Encoder support
- 作者：allen1279960730（外部）
- 状态：OPEN、非 draft、mergeable、0 comments / 0 reviews；本轮为首次回复。
- base：`m5-dev @ e373ddcfe19e00bdc3915162489988971fc1f1ae`
- head：`ed45c00dc0db8e776b770b846ebc660c484bd737`
- 变更：11 个文件，+687 / -0；新增 hub、sensor、binary_sensor、测试与 CODEOWNERS 一行。
- 来源关系：上游 `esphome/esphome#24379` 的移植（上游在 `b965d04` 已 APPROVED）；文档 PR 为
  `esphome/esphome.io#8479`。本评审针对 m5stack PR head。

## 2. 结论

状态：`PASS`（`virtual-device validation` + `host-level test` + `code-level verification`；
`hardware validation` `NOT RUN`）。未发现阻塞性问题。组件按 README/文档范围只暴露编码器步进、
8 路按键与拨动开关，不控制 RGB LED。

## 3. 协议与实现核对

| 项目 | 官方驱动 / Unit 模型 | PR 实现 | 结果 |
| --- | --- | --- | --- |
| I2C 地址 | 0x41 | `i2c_device_schema(0x41)`（`__init__.py:30`） | 一致 |
| 编码器计数器 | 0x00..0x1F，8 路 int32 LE | `REG_ENCODER=0x00`，每通道 4 字节小端（`m5stack_8encoder.cpp:11,81-93`） | 一致 |
| 增量寄存器 | 0x20..0x3F int32 LE，读后清零 | 未使用，组件对绝对计数器求差 | 可接受，非阻塞 |
| 按键 | 0x50..0x57，0=按下（低有效） | `REG_BUTTON=0x50`，`data == 0`（`m5stack_8encoder.cpp:12,95-122`） | 一致 |
| 拨动开关 | 0x60，0/1 | `REG_SWITCH=0x60`，`data != 0`，>1 判非法（`m5stack_8encoder.cpp:13,59-78`） | 一致 |
| 固件版本 | 0xFE uint8 | 读取失败时每次轮询重试，`dump_config` 显示 unknown（`m5stack_8encoder.cpp:54-57,131-135`） | 一致 |
| I2C 读事务 | 选寄存器后 STOP 再读 | 独立 `write(&reg,1)` + `read(data,len)`（`m5stack_8encoder.cpp:38-40`） | 符合厂商要求 |
| RGB LED | 0x70..0x8A，9 颗 | 不控制，PR 正文明确声明 | 范围一致 |

步进计算（`m5stack_8encoder.cpp:17-35`、`m5stack_8encoder.h:19-36`）：首读建立基线；
后续用 `uint32_t` 差值并按 int32 回绕解释为有符号 64 位 delta，`std::clamp` 到配置
`[min_value, max_value]`，只在变化时发布；读失败调用 `reset_baseline()`，恢复后不产生
虚假跳变。`sensor.py:30-43` 拒绝 `min_value >= max_value`，省略 `initial_value` 时裁剪到
区间；`publish_initial_value` 仅首次成功读后发布初始值。

验证/重复检查：`unique_platform_key`（`__init__.py:34-52`）在 base 缺少上游 helper 时本地
实现 seed 校验，`sensor.py:83-88` 与 `binary_sensor.py:37-42` 分别按 hub/channel 与
hub/type/channel 拒绝重复。实测重复 channel 配置在 `esphome config` 阶段报
`Each 8Encoder channel can only be configured once per hub`。

非阻塞观察：`setup()` 调用 `update()` 后没有同步 `last_update_`，`loop()` 首次进入会因
`now - 0 >= interval` 再读一轮；仅上电多一轮 I2C 事务，不影响功能。

## 4. 执行与证据

环境：macOS arm64；CPython 3.13.15；ESPHome 2026.11.0-dev；ESP-IDF 5.5.6；本机 Device
Service 实时 `/api/v1/devices` 与 `/api/v1/units` 核对 `cores3` esp32sim + `8encoder` Unit
模型（0x41，port-a，SDA=GPIO2/SCL=GPIO1）。

命令与结果：

- `python -m esphome config`：PR 示例与不带 hub id 的文档示例均 `Configuration is valid!`。
- `pytest tests/components/m5stack_8encoder/test_m5stack_8encoder_config.py -q`：37 passed。
- `script/cpp_unit_test.py m5stack_8encoder`：2 tests passed（边界/反转与回绕/恢复）。
- `script/test_build_components.py -e config -c m5stack_8encoder -t esp32-idf`：1 passed, 0 failed。
- `ruff check` / `ruff format --check`：通过。
- `esphome compile code/enc8-cores3.yaml`：Successfully compiled program；
  factory.bin 312912 bytes，SHA256
  `44b2be6deacd99cb61fc35815b548dd764a2880c11b0da51e2251370d90ea13a`；
  Device Service 导入后兼容性 PASS，firmware_id
  `eb55d702dc6be7d602cf75b6a62f69dc3d3ff7f24ba245084a502aa065e2db58`。
- CI（run 52207872357）：组件批次验证阶段 `1 passed, 0 failed`，作业失败仅因后置
  `ccache: command not found`；C++ unit、clang-tidy、memory impact 通过；pytest 失败为 base
  `lp5562` 导入与 34 个既有组件缺少 DOMAIN 的断言；lint/pylint/ci-custom 失败均在既有
  m5-dev 文件，日志无 `m5stack_8encoder`；下游 device-builder 失败为 `xiao_ble` 清单不同步；
  External component comment 因仓库缺少 App client-id 配置失败。

### 虚拟设备运行

探针 `code/enc8-cores3.yaml` 配置 8 路 sensor（min=-100, max=100, initial=0,
publish_initial_value=true）、8 路 button 与 1 路 switch，每 5s 直接回读寄存器并打印
binary sensor 状态；启动 8s 后经 guest I2C 向 0x00..0x1F 写入新计数器值。

| 会话 | 初始 counters / pressed / switch-on | 组件输出 | 回读 |
| --- | --- | --- | --- |
| A | [1000,-1000,2147483647,-2147483648,0,5,-5,100] / [T,F,T,F,T,F,T,F] / true | 初值 0；更新后 ENC1=5, ENC2=-10, ENC3=1, ENC4=-1, ENC5=100, ENC6=-100, ENC7 无变化, ENC8=1；`b=10101010 sw=1` | ch1=1000→1005, btn1=0, sw=1, fw=1 |
| B | 同 counters / [F,T,F,T,F,T,F,T] / false | 步进输出同 A；`b=01010101 sw=0` | ch1=1000→1005, btn1=1, sw=0, fw=1 |

写入的新计数器为 [1005,-1010,-2147483648,2147483647,200,-200,-5,101]：
ENC3/ENC4 验证 INT32 正反向回绕，ENC5/ENC6 验证上下限裁剪，ENC7 验证零增量不发布。
两组会话均记录 `M5Stack 8Encoder: Address: 0x41 / Firmware version: 1`。

## 5. 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | esp32-idf 组件 config runner、完整 CoreS3 固件编译通过；CI 组件批次验证 1 passed |
| transport | PASS | 虚拟 I2C 读写 0x00/0x50/0x60/0xFE 成功，固件版本回读 1 |
| device_response | PASS | 两组会话按键低有效与开关 ON/OFF 状态与 fixture 一致 |
| data_behavior | PASS | 8 路步进增量、INT32 回绕、min/max 裁剪、初值发布与零增量抑制符合预期 |
| visual_or_physical | NOT RUN | 无实体 Unit；机械/电气/光学/掉电保持未验证 |
| host tests | PASS | schema pytest 37 passed；C++ 单测 2 passed；ruff 通过 |
| hardware validation | NOT RUN | 本机无 Unit 8Encoder；作者上游硬件测试仅作作者证据引用 |

## 6. 验证边界

- `hardware validation` `NOT RUN`：无实体 Unit 8Encoder；编码器机械手感、按键/拨动开关
  物理时序、I²C 波形、电气特性与掉电保持未验证。
- esp32sim 输入在会话创建时固定；按钮/开关用创建 fixture 验证，计数器变化来自探针固件
  经 guest I2C 写入模型寄存器，不等同外部控制器实时输入边沿或 IRQ。
- 读取失败、非法寄存器值 >1 的告警与恢复路径仅代码级核对，未在虚拟设备注入失败或非法值。
- 组件按设计不控制 RGB，RGB 寄存器未测试。
- 本地无 `clang-format`，未单独执行；CI lint 作业因既有 m5-dev 文件被 prek 改写而失败，
  输出中未出现 `m5stack_8encoder` 路径。

## 7. 风险与回滚

纯新增组件，不改核心文件或既有组件；回滚即删除 `m5stack_8encoder` 组件目录、测试目录与
CODEOWNERS 一行。只读评审，未关闭 PR、未 push、未修改作者分支，仅发布一条英文评审评论。

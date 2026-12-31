# m5stack/esphome PR #19 CoreMatrix TM1680 点阵显示评审报告

## 1. 条目与范围

- PR：https://github.com/m5stack/esphome/pull/19
- 标题：[m5stack_tm1680] Add CoreMatrix TM1680 LED matrix display
- 作者：allen1279960730（外部用户，英文条目）
- 状态：OPEN、非 draft；处理时 0 comments / 0 reviews，本轮为首次回复。
- base：`m5-dev @ e373ddcfe19e00bdc3915162489988971fc1f1ae`
- head：`b256731674786f39df87e0b754bad425ee19524d`
- 变更：7 个文件，+187 / -0；新增 `esphome/components/m5stack_tm1680/` display 平台、`tests/components/m5stack_tm1680/` 测试配置和 `CODEOWNERS` 一行；未改核心文件。

## 2. 结论

状态：`PARTIAL`（`virtual-device validation` + `host-level test` + `code-level verification`；`hardware validation` `NOT RUN`）。实现的核心协议与渲染正确，但有两项需要在合并前处理：

1. **缺少组件 `DOMAIN` 常量**：`esphome/components/m5stack_tm1680/__init__.py` 未定义 `DOMAIN = "m5stack_tm1680"`。本地 `script/ci-custom.py m5stack_tm1680` 只报这一条错误；CI 的 `Run script/ci-custom` 日志也命中该文件，`pytest` 的 `test_every_component_defines_its_domain` 失败列表包含 `m5stack_tm1680`。
2. **默认配置不输出点阵**：`duty_` 初始为 0，`setup()` 不初始化/上电，`update()` 调用 `do_update_()` 后 `flush_()` 因 `duty_ == 0` 直接返回。只有用户显式调用 `set_level(>0)` 才会写 TM1680 并打开 `power_switch`。PR 示例未调用 `set_level`；示例中的 `platform: template` optimistic switch 也没有任何硬件动作，无法打开由 M5IOE1 IO4（`PYB_LEDS_EN`）门控的 TM1680 电源。虚拟设备实测在正常 display lambda 连续绘制 7 s 后帧仍为全黑，调用 `set_level(1.0)` 后正常显示。

## 3. 协议与实现核对

对照官方 M5GFX `Panel_TM1680`（`src/lgfx/v1/panel/Panel_TM1680.hpp/.inl`）与 CoreMatrix 文档（TM1680 7 位地址 0x72，SDA=GPIO0，SCL=GPIO1，M5IOE1 IO4 控制 LED 点阵电源）：

| 项目 | 官方驱动 / 文档 | PR 实现 | 结果 |
| --- | --- | --- | --- |
| I2C 地址与引脚 | 0x72；SDA=GPIO0，SCL=GPIO1 | 探针以 0x72、GPIO0/GPIO1、100 kHz 运行 | 一致 |
| 帧写入 | 先写 0x00 RAM 地址，再写 32 字节；每行 2 字节 | `frame_[33]`，首字节 0x00，其余 32 字节按行存储 | 一致 |
| 像素位序 | `v |= 1 << ((bit > 3) ? (bit & 3) : (4 + bit))`，等价于 `(x & 7) ^ 4` | `mask = 1U << ((x & 7) ^ 4)` | 一致；虚拟帧逐像素匹配 |
| 初始化 | 0x80, 0xA4, 0x98, 0x81, PWM duty, 0x83 | `{0x80,0xA4,0x98,0x81,0x82}`，写帧，再写 `{0xB0+duty-1,0x83}` | 一致；虚拟 TM1680 模型接受并渲染 |
| 亮度映射 | `0xB0..0xBF` 对应 duty 1/16..16/16；0 发 LED_OFF | `ceil(level*16)` clamp 0..16；`0xB0+duty-1`；0 发 `{0x82,0x80}` 并关电源 | 一致；1.0 全亮、0.5 调光、0 全黑 |
| `set_hex` | 32 字节行主序、MSB-first | 校验长度/十六进制，整体解析后再更新像素 | 一致；非法短串返回 false，合法模式渲染正确 |
| 上电与电源 | 点阵电源由 M5IOE1 IO4 门控 | `power_switch` 仅在 `set_level()` 冷启动/关断和 `on_shutdown()` 中操作 | 动作本身正确，但默认不调用 `set_level()` 时永不触发 |

代码位置：

- 平台 schema/codegen：`esphome/components/m5stack_tm1680/display.py`
- 组件命名空间：`esphome/components/m5stack_tm1680/__init__.py`（缺 `DOMAIN`）
- 显示实现：`esphome/components/m5stack_tm1680/matrix_display.h`、`matrix_display.cpp`
- 测试：`tests/components/m5stack_tm1680/common.yaml`、`test.esp32-idf.yaml`

## 4. 执行与证据

环境：macOS arm64；CPython 3.13.15；ESPHome 2026.11.0-dev；ESP-IDF 5.5.6；本机 Device Service 实时 `/api/v1/devices` 返回 `corematrix` profile（`supported: true`、`creatable: true`、`backend: esp32sim`、display `white-led-matrix` 16x16 driver TM1680）。

探针 `code/probe.yaml`：

- ESP32-C61 目标：`board: esp32-c61-devkitc1-n8r2`、`flash_size: 16MB`（仓库当前无 `m5stack-corematrix` 板卡定义）。
- I2C：SDA=GPIO0，SCL=GPIO1，100 kHz。
- `m5ioe1`（地址 0x4F，`reset: false`）与 `switch: platform: gpio`（M5IOE1 pin 3 / IO4）作为 `power_switch`。
- `display: platform: m5stack_tm1680`，地址 0x72，`update_interval: 1s`，`auto_clear_enabled: false`。
- `on_boot` 通过标记依次驱动：未调用 `set_level`、`set_level(1.0)`、切换图案、`set_level(0.5)`、`set_level(0)`、`set_level(1.0)`、`set_hex(64 个 'F')`、`set_hex(已知 64 位模式)`。

命令与结果：

- `esphome config code/probe.yaml`：`Configuration is valid!`。
- `script/test_build_components.py -e config -c m5stack_tm1680 -t esp32-idf`：1 passed, 0 failed。
- `ruff check`、`ruff format --check`、`clang-format --dry-run --Werror`：新增文件全部通过。
- `script/ci-custom.py m5stack_tm1680`：FAIL，缺少 `DOMAIN = "m5stack_tm1680"`。
- `esphome compile code/probe.yaml`：Successfully compiled program；`firmware.factory.bin` 309200 bytes，SHA256 `6a46c44701c5c5d711212db77cd7e91a5fe0864ef06eacc618a41a55dd48b1b6`；Device Service 导入成功，`firmware_id` `c67497da6cd90e1e3fa9d34978c55a3c15ab21cba84cf5630a53275a754429bf`。

### 虚拟设备运行

会话 `233db41d688b4d6cb6dcd6d8689fd8ad`（`corematrix` / `esp32sim`）串口记录 `setup() finished successfully!`、M5IOE1 地址 0x4F、GPIO switch `Pin: 3 via M5IOE1`，无 I2C/组件告警。在稳定标记处读取 `frame.png`（16x16）：

| 标记 | 触发状态 | 观察到的帧 | 预期 | 结果 |
| --- | --- | --- | --- | --- |
| `S0_BEFORE_LEVEL` | 正常 lambda 绘制 7 s，未调用 `set_level` | 256 像素全黑 | 说明默认不输出 | 符合当前实现，暴露问题 2 |
| `S1_STABLE` | `phase=0` 图案 + `set_level(1.0)`（power=1） | 6 个白像素 `(0,0),(1,2),(3,14),(7,8),(8,8),(15,15)` | 相同 6 点 | PASS |
| `S2_STABLE` | `phase=2` 图案 | 6 个白像素 `(0,15),(4,4),(5,5),(10,3),(12,12),(15,0)` | 相同 6 点 | PASS |
| `S3_DUTY8_STABLE` | `set_level(0.5)`（power=1） | 6 点颜色 `(123,125,123)`，其余 `(0,0,0)` | 调光输出 | PASS |
| `S4_OFF_STABLE` | `set_level(0.0)`（power=0） | 256 像素全黑 | 全黑 | PASS |
| `S5_REON_STABLE` | `set_level(1.0)`（power=1） | 恢复 `S2` 的 6 个白像素 | 恢复显示 | PASS |
| `S6_HEX_STABLE` | `set_hex(std::string(64,'F'))` | 256 像素全白 | 全白 | PASS |
| `S7_PATTERN_STABLE` | `set_hex` 已知 64 位模式 | 3 个白像素 `(0,0),(0,8),(15,15)` | 相同 3 点 | PASS |

`set_hex("00")` 返回 false，合法 64 位串返回 true。帧文件与 SHA256 见 `evidence/07-virtual-device-summary.md` 与 `evidence/frames/`。

## 5. 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | ESP-IDF 5.5.6 完整探针编译成功；CI 组件批次测试编译日志显示组件构建 OK |
| transport | PASS | 虚拟 I2C 上 TM1680 初始化、帧写入、亮度命令均被模型接受 |
| device_response | PASS | 帧图像与预期像素集合逐点一致；`set_hex` 返回值符合预期 |
| data_behavior | PASS | 图案切换、亮度 0.5 调光、0 关屏、恢复、全白、已知模式均正确 |
| visual_or_physical | PARTIAL | 虚拟 16x16 帧正确；真实 LED 光度/光谱/供电未验证 |
| host tests | PASS | 配置校验、组件 config runner、ruff、clang-format 通过；仓库级 `test_every_component_defines_its_domain` 因缺 `DOMAIN` 把该组件列入失败 |
| CI | PARTIAL | 组件批次编译通过但后置步骤 `ccache: command not found`；`ci-custom` 与 `pytest` 命中新组件缺 `DOMAIN`；其余失败来自 base 既有问题、仓库 App 凭据缺失、下游 manifest 既有不同步与 LP5562 基线导入错误 |
| hardware validation | NOT RUN | 本机无实体 CoreMatrix |

## 6. 未覆盖项与边界

- `hardware validation` `NOT RUN`：无实体 CoreMatrix。真实 TM1680 亮度曲线、LED 光学表现、I²C 波形、上电时序与供电行为未验证。
- 未做 I²C 故障注入：`flush_()` 与 `set_level()` 的写失败告警分支只做代码级核对。
- 探针板型使用 `esp32-c61-devkitc1-n8r2` + `flash_size: 16MB`，不是仓库内不存在的 `m5stack-corematrix` board 定义；固件在 `corematrix` esp32sim profile 中启动成功。
- 未验证 M5PM1 初始化或低功耗路径；探针仅通过 M5IOE1 pin 3 控制点阵电源。

## 7. 风险与回滚

本 PR 只新增组件目录、测试配置与 CODEOWNERS 一行，不改核心文件。只读评审：未关闭 PR、未 push、未修改作者分支，仅发布一条英文评论。合并前建议修复 `DOMAIN` 常量，并明确/实现默认点亮策略与真实电源开关示例；若不接受默认点亮，至少应把 `set_level` 用法和 M5IOE1 电源开关接入写入 PR 示例/文档，避免用户按示例配置后点阵不亮。

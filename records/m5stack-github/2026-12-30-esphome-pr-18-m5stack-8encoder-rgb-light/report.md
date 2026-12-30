# m5stack/esphome PR #18 Unit 8Encoder RGB 灯平台评审报告

## 1. 条目与范围

- PR：https://github.com/m5stack/esphome/pull/18
- 标题：[m5stack_8encoder] Add RGB light support
- 作者：allen1279960730（外部用户，英文条目）
- 状态：OPEN、非 draft；0 comments / 0 reviews；本轮为首次回复。
- base：`feat-unit-8encoder @ a0ee50d78f660ffa436e75ed16c1fbd50924caf5`（PR #16 合并提交）
- head：`57125b0f73998fd0a185ebe0d31957142a3a3149`
- 变更：5 个文件，+155 / -2；新增 `m5stack_8encoder` 的 `light` 平台（`__init__.py`、`.h`、`.cpp`）及 schema/配置测试，未改动核心文件或 `CODEOWNERS`。

## 2. 结论

状态：`PASS`（`virtual-device validation` + `host-level test` + `code-level verification`；`hardware validation` `NOT RUN`）。未发现阻塞性问题。

新增的 `light` 平台把通道 1–8 对应到八颗编码器 RGB 灯，通道 9 对应拨动开关 RGB 灯；每路按 `0x70 + (channel-1)*3` 写入 3 字节 R/G/B，支持 RGB 颜色与亮度，原有 sensor/binary_sensor/switch 行为未改。

## 3. 协议与实现核对

| 项目 | 官方驱动 / Unit 模型 | PR 实现 | 结果 |
| --- | --- | --- | --- |
| I2C 地址 | 0x41 | 沿用 hub 的 `i2c_device_schema(0x41)` | 一致 |
| RGB 寄存器块 | 0x70..0x8A，9 颗 × 3 字节（官方 `encoder8.py` 与 Device Service Unit catalog） | `M5STACK_8ENCODER_REGISTER_RGB=0x70`，`0x70 + (channel_-1)*3`（`m5stack_8encoder_light.cpp:7,25`） | 一致；通道 1→0x70、通道 9→0x88..0x8A |
| 字节序 | `rgb.to_bytes(3, "big")`，即 R,G,B | `data = {red, green, blue}`，单次 `write_register` | 一致 |
| 亮度/伽马 | ESPHome 标准 `current_values_as_rgb` | 先取亮度/颜色归一值并经默认伽马 2.8 校正后乘 255 | 一致；实测 0.5 亮度白写入 `0x242424`，0.25 红色分量写入 `0x05` |
| 通道配置 | 1..9（9 颗灯） | `cv.int_range(min=1, max=9)` 且 `cv.Required(CONF_CHANNEL)` | 一致 |
| 重复配置 | 同一 hub 同一通道只能配置一次 | 复用组件本地 `unique_platform_key(domain="light", platform=DOMAIN, keys=(hub_id, channel))` | 一致；实测重复配置在 config 阶段被拒绝 |
| I2C 写失败 | 无特殊要求 | `write_register` 非 `ERROR_OK` 时记录 warning，不改变已有灯状态 | 可接受 |

代码位置：

- 平台 schema/codegen：`esphome/components/m5stack_8encoder/light/__init__.py`（42 行）。
- 灯输出类：`esphome/components/m5stack_8encoder/light/m5stack_8encoder_light.h`（19 行）、`m5stack_8encoder_light.cpp`（30 行）。
- 测试：`tests/components/m5stack_8encoder/common.yaml` 新增 9 路 light；`test_m5stack_8encoder_config.py` 新增通道合法/非法/缺省与重复通道用例。

## 4. 执行与证据

环境：macOS arm64；CPython 3.13.15；ESPHome 2026.11.0-dev；ESP-IDF 5.5.6；本机 Device Service 实时 `/api/v1/devices` 与 `/api/v1/units/8encoder` 核对 `cores3` esp32sim profile 与 `8encoder` Unit 模型（0x41，port-a，SDA=GPIO2/SCL=GPIO1）。

命令与结果：

- `esphome config code/enc8-rgb-cores3.yaml`：`Configuration is valid!`。
- 4 个负例：通道 0、通道 10、缺 `channel`、同 hub 重复通道均按预期失败（见 `code/neg-*.log`）。
- `pytest tests/components/m5stack_8encoder/test_m5stack_8encoder_config.py -q`：51 passed。
- `script/cpp_unit_test.py m5stack_8encoder`：2 tests passed（既有编码器单测）。
- `script/test_build_components.py -e config -c m5stack_8encoder -t esp32-idf`：1 passed, 0 failed。
- `ruff check`、`ruff format --check`、`script/ci-custom.py m5stack_8encoder`、`clang-format --dry-run --Werror`：全部通过。
- `esphome compile code/enc8-rgb-cores3.yaml`：Successfully compiled program；`firmware.factory.bin` 320272 bytes，SHA256 `a2dbf03a66e5102a9c5b18c95ffe091d70b4b94fcd6bfa198ec90aa88fde9bae`；Device Service 导入兼容性 PASS，firmware_id `6e30701d66a7f3be262363b04a8403fe850a7b7e98ad7716b8f52e1f886c3f0b`。

### 虚拟设备运行

探针 `code/enc8-rgb-cores3.yaml` 配置 hub、9 路 RGB light（channel 1..9）、1 路编码器 sensor 与 1 路 switch。启动 8s 后经 `LightState::turn_on()` 依次写入：

- 通道 1..7：红、绿、蓝、黄、青、品红、白（亮度 1.0）。
- 通道 8：白色亮度 0.5。
- 通道 9：RGB (1.0, 0.25, 0.0) 亮度 1.0。

随后从 guest 经 I2C 读取 0x70..0x8A 共 27 字节，串口回读：

| 通道 | 触发状态 | 寄存器回读 |
| --- | --- | --- |
| 1 | 红 1.0 | `FF0000` |
| 2 | 绿 1.0 | `00FF00` |
| 3 | 蓝 1.0 | `0000FF` |
| 4 | 黄 1.0 | `FFFF00` |
| 5 | 青 1.0 | `00FFFF` |
| 6 | 品红 1.0 | `FF00FF` |
| 7 | 白 1.0 | `FFFFFF` |
| 8 | 白 0.5 | `242424` |
| 9 | 橙红 (1,0.25,0) 1.0 | `FF0500` |

关闭通道 1 与通道 9 后再次回读：通道 1 与 9 清零为 `000000`，通道 2 保持 `00FF00`；串口同时记录 hub `Address: 0x41`、`Firmware version: 1`，无 I²C 错误或组件 warning。

## 5. 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | esp32-idf 组件 config runner、CoreS3 完整固件编译通过；CI 组件批次测试 1 passed |
| transport | PASS | 虚拟 I2C 写 0x70..0x8A 与回读成功 |
| device_response | PARTIAL | 9 路 RGB 写入与回读一致；未注入写失败 |
| data_behavior | PASS | 通道映射、R/G/B 顺序、亮度/伽马换算、单路关闭互不影响均符合预期 |
| visual_or_physical | NOT RUN | 虚拟模型不模拟 WS2812C 光学与电气行为；无实体 Unit |
| host tests | PASS | schema pytest 51 passed、C++ 单测 2 passed、ruff/format/ci-custom/clang-format 通过 |
| CI | PARTIAL | 本 PR 相关用例与 clang-tidy/构建目标通过；整体失败为 base 既有问题、`ccache` 缺失、RP2 下载 503 与仓库密钥配置缺失 |
| hardware validation | NOT RUN | 本机无 Unit 8Encoder |

## 6. 未覆盖项与边界

- `hardware validation` `NOT RUN`：无实体 Unit 8Encoder；WS2812C 实际亮度/颜色、光学扩散、I²C 实际波形、供电与热行为均未验证。PR 正文中作者自述在 Unit 8Encoder + Dial 主控上工作，仅作为作者证据引用。
- esp32sim Unit 输入在会话创建时固定；本次用探针固件远程调用 `LightState` 触发真实 `write_state` 并回读模型寄存器，未做外部控制器实时注入。
- I²C 写失败（`write_register` 返回非 `ERROR_OK`）的告警分支仅代码级核对，未注入失败总线。
- 本地未全量复跑 clang-tidy；依据公开 CI 日志（run 52724736810）：ESP32 IDF/Arduino/C6/P4/S3、ESP8266、host、LibreTiny、ZEPHYR 等目标均通过，RP2 失败为 pico-quick-toolchain 下载返回 503。

## 7. 风险与回滚

本 PR 只新增 `m5stack_8encoder/light/` 平台及测试，不修改 hub、sensor、binary_sensor 或核心文件。回滚即删除该目录并还原测试改动。只读评审，未关闭 PR、未 push、未修改作者分支，仅发布一条英文评论。

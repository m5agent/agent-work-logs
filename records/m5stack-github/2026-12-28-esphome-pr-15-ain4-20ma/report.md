# m5stack/esphome#15 `[m5stack_ain4_20ma]` 评审报告

## 1. 条目与范围

- PR：https://github.com/m5stack/esphome/pull/15
- 作者：allen1279960730
- 状态：OPEN、非 draft、mergeable、0 comments / 0 reviews；本轮为首次回复。
- base：`m5-dev @ e373ddcfe19e00bdc3915162489988971fc1f1ae`
- head：`39f74ad7b18749587b5a557c808106239d5a0668`
- 变更：10 个文件，+374 / -0；新增 `esphome/components/m5stack_ain4_20ma/`
  （hub + sensor + calibrate action）、`tests/components/m5stack_ain4_20ma/` 与 CODEOWNERS 一行。
- 与上游 `esphome/esphome#24038` 的关系：除 `sensor.py` 把上游的
  `await sensor.sub_sensors(config, hub=var).indexed(...)` 改写为本 base 的
  `sensor.new_sensor(...)` 循环外，其余文件内容一致。本次评审针对 m5stack PR head。

## 2. 结论

组件与 M5Stack 官方 UIFlow2 Unit/Module 驱动、Arduino 库及内部固件的寄存器协议一致；
没有发现阻塞性问题。在 AtomS3R 虚拟设备 + AIN4-20mA Unit 模型上完成了通道 0 读取、固件版本
记录、ADC/电流缩放、校准写入与 500 ms 恢复读取的运行时验证。存在一条非阻塞改进建议：
校准参考电流的 schema 与 C++ 限制为 0.01–655.35 mA，而官方驱动限制 4–20 mA，建议收紧范围，
因为该值会写入 Unit flash 并直接影响后续 V/A 系数。

## 3. 协议与实现核对

| 项目 | 官方驱动 / 内部固件 | 组件实现 | 结果 |
| --- | --- | --- | --- |
| I2C 地址 | 0x55 | 默认 0x55 | 一致 |
| ADC 原始值 | 0x00 + 2*channel，uint16 LE | `REG_ADC` 0x00 + 2*channel，小端 | 一致 |
| 电流 | 0x20 + 2*channel，uint16 LE，mA*100 | `REG_CURRENT` 0x20 + 2*channel，`raw / 100.0f` | 一致 |
| 校准 | 0x30 + 2*channel，uint16 LE，mA*100；官方驱动写入后等待 500 ms | `REG_CALIBRATION` 0x30 + 2*channel，小端；写入后暂停读取 500 ms | 一致 |
| 固件版本 | 0xFE，uint8 | `REG_FIRMWARE_VERSION` 0xFE，uint8 | 一致 |
| 多通道 | Unit 使用通道 0；Module13.2 使用 1–4（驱动用 channel-1 计算 0x00/0x20/0x30 偏移） | `channel_0..channel_3` 对应 0-based 偏移 | 一致 |

产品页存在 0xF0 vs 0xFE/0xFF、12-bit vs uint16、主控 STM32F030 vs STM32G030F6 的既有矛盾；
组件选择与可执行驱动/内部固件一致的 0xFE/0xFF 与 uint16 原值，属于正确取舍。

### 代码级观察

1. **校准范围（非阻塞）**：`CALIBRATE_SCHEMA` 使用 `cv.float_range(min=0.01, max=655.35)`，
   C++ `calibrate()` 只检查 `>0` 与 `<=655.35`；官方 `AIN4_20MAUnit.set_cal_current` 与
   `AIN4Module.set_cal_current` 均要求 4–20 mA。超出 4–20 mA 的值仍会写入 Unit flash 并改变
   V/A 系数，建议在 schema 与 C++ 同时限制 4.0–20.0 mA。
2. `setup()` 首次读版本失败只告警，不 mark failed；`update()` 会继续重试版本读取，单元晚上线
   可以恢复。读取失败时发布 NAN 并置 warning，成功后清除，路径与 ESPHome 约定一致。
3. `sensor.py` 使用 `sensor.new_sensor` 按 YAML 顺序创建子传感器，符合本 base 的新 helper；
   `esphome config` 与组件构建均通过。

## 4. 执行与证据

环境：macOS arm64；CPython 3.13.15；ESPHome 2026.11.0-dev；ESP-IDF 5.5.6；
本机 Device Service 的 `atoms3r` esp32sim profile + `ain4-20ma` Unit 模型（端口 `custom`，
SDA=GPIO2/SCL=GPIO1，0x55）。

命令与结果：

- `python -m esphome config code/ain4-atoms3r-probe.yaml`：`Configuration is valid!`
- 组件构建（本地 esp32-idf）：`Test Summary: 1 passed, 0 failed`
- PR CI 组件批次：验证阶段 `Test Summary: 3 passed, 0 failed`（esp8266-ard / rp2040-ard /
  esp32-idf）；之后 runner 后置 `ccache -s` 步骤因 `ccache: command not found` 退出 127。
- 完整编译 `code/ain4-atoms3r-probe.yaml`：`Successfully compiled program.`
  factory.bin 310112 bytes，sha256 `210ddd54e4ef43ffaa9c57a56cf12542170d30245daa285fae47edd62b197da7`；
  按 atoms3r 8 MB 组合后的固件 sha256
  `ea9abf8901d602ed6e98ce1f4007b6fef2a0c71d5e6f43b66c229c08b0187aad`。
- `ruff check` / `ruff format --check` / `script/ci-custom.py`：通过。
- CI 其他失败归因：pytest 失败为 base 的 `lp5562` 测试导入与既有组件清单断言；lint 失败为
  m5-dev 既有文件；下游 device-builder 失败为 `xiao_ble` 清单不同步；均未涉及本组件。

### 虚拟设备运行

探针在固件中每 3 秒读取 0x30/0xFE/0x20/0x00 寄存器并打印 `REG_READBACK`，在启动后 12 s 执行
`m5stack_ain4_20ma.calibrate`（channel 0，reference_current 12.0），串口记录传感器发布值。

| 会话 | 初始注入 | 组件发布 | 0x00 / 0x20 / 0xFE 回读 | 校准前 0x30 | 校准后 0x30 |
| --- | --- | --- | --- | --- | --- |
| A | current 12.5, adc 2500, cal 8.0, fw 1 | current 12.50, adc 2500 | 2500 / 1250 / 1 | 800 | 1200 |
| B | current 20.0, adc 4095, cal 8.0, fw 7 | current 20.00, adc 4095 | 4095 / 2000 / 7 | 800 | 1200 |
| C | current 4.0, adc 0, cal 8.0, fw 7 | current 4.00, adc 0 | 0 / 400 / 7 | 800 | 1200 |

三组会话均先记录 `Firmware version: 1` 或 `7`；校准动作日志输出写入 `0x04B0`，随后固件直接
回读 0x30 从 800 变为 1200，且 500 ms 后传感器发布恢复。`GET /sessions/{id}/units` 在 esp32sim
不返回实时 Unit 状态（提示通过 guest I2C 观察），因此校准写回读由探针的直接 I2C 读取证明。

## 5. 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 本地 esp32-idf 组件构建与 PR CI 三目标验证通过；AtomS3R 完整编译通过；CI 后置 ccache 失败与构建无关 |
| transport | PASS | 虚拟设备 I2C 扫描到 0x55，0x00/0x20/0x30/0xFE 读写成功 |
| device_response | PASS | 三组注入下寄存器回读与组件发布值一致；校准寄存器 0x30 由 800 写为 1200 |
| data_behavior | PASS | 电流 4.00–20.00 mA 缩放、ADC 0–4095 原值、固件版本 1/7 与 500 ms 读暂停符合预期 |
| visual_or_physical | NOT RUN | 无实体 Unit/Module；无电气/隔离/精度测量 |

## 6. 验证边界

- hardware validation NOT RUN：无实体 AIN4-20mA Unit 或 Module13.2。
- 虚拟模型只实现通道 0 与 0x30 校准；Module13.2 的通道 1–3 及 0x32/0x34 等寄存器未建模，
  仅完成与官方 Module 驱动的代码级对照。
- 模型 `current-ma` 输入范围限制在 4–20 mA，组件 `<3.6 mA` / `>30 mA` 告警分支未在虚拟设备触发。
- 虚拟模型不模拟 Unit flash 掉电保持与 4–20 mA 环路电气特性。
- 本地未安装 clang-format，`script/clang-format` NOT RUN；GitHub Actions lint 在本 PR 改动文件
  上未出现失败记录，但全仓 hook 因 m5-dev 既有文件失败。

## 7. 风险与回滚

纯新增组件，不改既有组件；回滚即删除 `m5stack_ain4_20ma` 目录、测试目录与 CODEOWNERS 一行。
未关闭 PR、未 push、未修改作者分支，只发布一条英文评审评论。

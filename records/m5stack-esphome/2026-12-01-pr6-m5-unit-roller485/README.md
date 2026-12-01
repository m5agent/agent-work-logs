# m5stack/esphome#6 Unit Roller485 组件评审

- 日期：`2026-12-01`
- 结果：`PARTIAL`（virtual-device validation + host-level test + code-level verification；
  实机 NOT RUN）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome/pull/6>
- 源码版本：`m5stack/esphome @ 511df0f25407469538b5ab9128e9dd776f09faee`（PR head），
  base `m5-dev @ 8a412b0a2fa01b0d861c3f40a1f5b1ab78f4ac8e`
- 环境：macOS arm64；CPython 3.13 venv 中的 ESPHome 2026.11.0-dev；ESP-IDF 5.5.6；
  本机 Device Service 的 `cores3` QEMU profile 与 `roller485` Unit 模型（PORT.A，0x64）
- 已发布回复：<https://github.com/m5stack/esphome/pull/6#https://github.com/m5stack/esphome/pull/6#issuecomment-7308199803>

## 结论

PR 新增 `m5_unit_roller485` hub 以及 sensor/text_sensor/switch/select/number/button/light
子平台。寄存器地址、字段宽度、字节序、缩放、RGB 顺序、模式编号和 stall-reset 写入均与
`M5Unit-Roller485-Internal-FW@7216b24` 及 `M5Unit-Roller@90c84dd` 一致；未发现阻塞性缺陷。

在 CoreS3 虚拟设备 + Roller485 模型上，组件启动后扫描到 0x64、读到固件版本 3，并通过
I2C 写入了 mode、速度/位置目标、速度/位置最大电流、电机输出、stall protection 和 RGB；
guest 侧 raw 寄存器回读与组件语义一致。主机单测 22/22 通过，esp32-idf 组件构建 1/1 通过。

证据等级：`virtual-device validation`（仅 I2C 寄存器/事务面）+ `host-level test` +
`code-level verification`。电机、负载、堵转、电流/温升、LED 光学和 RS485 电气/帧层均
`NOT RUN`。

## 关键证据

- 协议对照：`M5Unit-Roller485-Internal-FW@7216b24` 的 `i2c_protocol.c` / `mysys.h`，
  `M5Unit-Roller@90c84dd` 的 `unit_roller_common.hpp` / `unit_rolleri2c.cpp`，以及
  UIFlow2 `unit/roller485.py`；见 `evidence/02-protocol-crosscheck.md`。
- 主机单测：`script/cpp_unit_test.py m5_unit_roller485` → 22/22 PASS。
- 组件构建：`script/test_build_components.py -c m5_unit_roller485 -t esp32-idf` →
  `1 passed, 0 failed`。
- CoreS3 启动：`Found device at address 0x64`、`Firmware version: 3`、
  `setup() finished successfully!`；整轮串口没有通信失败告警。
- 虚拟设备 raw 回读：
  - Speed：`0x40=150000`（1500.00 rpm）、`0x50=80000`（800.00 mA）；
  - Position：`0x01=2`、`0x80=9025`（90.25 deg）、`0x20=60000`（600.00 mA）；
  - LED：`0x10=0x64`、`0x30..0x33 = 00 80 FF 01`（B/G/R=0/128/255，user mode）；
  - Motor/stall：`0x00` 1→0、`0x0F` 1→0；
  - 状态文本：`Standby`（system 0），另一次会话在电机运行并写 stall-reset 后出现
    `Running`（system 1）。
  详见 `evidence/09-register-decoded.md`。

## 提出的非阻塞观察

1. `0x33` 只在每次连接后的第一次 LED 写入时写入；之后 `write_led_()` 只写 3 个颜色字节
   （`m5_unit_roller485.cpp:203-210`，缓存 `led_mode_set_` 在 `:45` 只于重连时清空）。
   Unit 自己的 OLED 菜单可以把 `rgb_show_mode` 改回 0（固件 `u8g2_disp_menu_8_1()`），
   此后 `light.turn_on` 的颜色不会显示，直到 ESP 重连/重启。建议每次写 4 字节，或在
   `read_settings_()` 中读 0x33 并在为 0 时清缓存。
2. V4 固件还有 `MODE_POS_SPEED = 5`，且 I2C 写模式接受 `< MODE_MAX`；组件的 select 只有
   1..4，`read_settings_()` 对 >4 不发布（`m5_unit_roller485.cpp:87`）。若 mode 5 不应
   暴露，建议在代码/文档里说明；若要暴露，需要第 5 个选项。
3. `MULTI_CONF = True` 且默认地址 0x64；两个 hub 都用默认地址时 `esphome config` 仍然
   通过，但会指向同一颗 Unit。组件没有暴露单元固件的 0xFF 改址寄存器，建议在文档中
   说明多台 Unit 必须先改址，或去掉 `MULTI_CONF`。

## 文件

- `report.md`：完整评审报告与执行命令
- `run.json`：结构化记录
- `evidence/`：PR 元数据、协议对照、host 测试、组件构建、配置校验、串口、Unit 采样、
  raw 寄存器解码、固件 import、CI 说明、模型边界、已发布回复
- `code/probe2.yaml` + `code/roller_regs.h`：可重建的 CoreS3 probe（phases + raw 回读）
- `patches/`：不适用（只读评审）

## 未覆盖项

- 无 Roller485 实机：电机转动/负载、真实堵转跳闸与恢复、电流/温升、LED 光学、OLED 菜单、
  RS485 帧层与电气均 `NOT RUN`。
- QEMU 模型不模拟电机物理，actual speed/position/current 读数停在模型默认值；非零读数
  的缩放只有 host 单测覆盖，虚拟设备只验证了 0 rpm/0 deg/0 mA、12 V、30 °C。
- 模型没有 RGB 的 QOM 属性，LED 证据来自 guest raw 寄存器回读和 host 单测。
- `fault`/`system-state` 是只读 QOM 属性，无法注入故障；0x0B stall-reset 的实际清故障
  效果未在虚拟设备上验证，host 单测覆盖了写入字节。
- `script/build_codeowners.py --check` 在 m5-dev 基线上因大量既有组件缺条目而失败；
  PR 自己的 `m5_unit_roller485` 条目与生成结果一致，详见 `evidence/11-ci-notes.md`。

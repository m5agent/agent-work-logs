# m5stack/esphome #10: Unit ByteSwitch / ByteButton component review

- 日期：`2026-12-15`
- 结果：`PASS`（virtual-device validation + host-level tests + builds；本机物理硬件 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome/pull/10>（作者 New-Kringster，OPEN，无既有评论）
- 源码版本：PR head `0431f731941edcd23217c2353d25747d148b76c0`，base `m5-dev @ e373ddcfe19e00bdc3915162489988971fc1f1ae`；14 个文件、820 行新增
- 环境：ESPHome 2026.11.0-dev（PR checkout），ESP-IDF 5.5.6；本机 Device Service 的 `cores3` + `esp32sim` runtime 与 `byteswitch` / `bytebutton` Unit 寄存器模型（PORT.A，0x46 / 0x47，400 kHz）

## 结论

未发现阻塞性缺陷。组件的配置 schema、状态位极性、地址默认值、9 颗 LED 的
单次 REG_COLOR 写入以及自动模式下的 0x70/0x90 写入都与厂商库/内部固件协议一致；
PR 自带配置验证 11/11、C++ 单测 11/11、esp32-idf 组件编译 1/1、两个 CoreS3
虚拟固件构建与虚拟设备会话均通过。

## 关键证据

- 配置验证：`pytest tests/component_tests/m5_unit_byte/test_init.py` → 11 passed。
- C++ 单测：`script/cpp_unit_test.py m5_unit_byte` → 11/11 passed。
- 组件构建：`script/test_build_components.py -e compile -c m5_unit_byte -t esp32-idf` → 1 passed。
- 虚拟设备（CoreS3 esp32sim + ByteSwitch/ByteButton Unit 模型）：
  - ByteSwitch 0x46：状态位图 0xA5 / 0x00 / 0xFF → `10100101` / `00000000` / `11111111`；寄存器回读 mode=1、9 路亮度=255、指示灯（LED8）收到蓝色。
  - ByteButton 0x47：状态位图 0x5A / 0xFF / 0x00 → `10100101` / `00000000` / `11111111`；寄存器回读 mode=0、9 路亮度=255、LED0 红/LED8 蓝。
  - 协议对照 `m5stack/M5Unit-ByteButton` 与两个 Internal-FW 仓库，确认 0x46/0x47、位图、0x70/0x90 自动色、LED8 指示灯和 BGR0 字节序。

## 文件

- `report.md`：完整评审记录
- `run.json`：结构化记录
- `evidence/`：配置/单测/构建摘要、虚拟设备会话结果与串口日志、静态校验
- `code/`：CoreS3 YAML 与虚拟设备驱动脚本

## 未覆盖项

- 本机无实体 Unit，`hardware validation` `NOT RUN`；作者正文的 Core Basic 实测只作为作者证据引用。
- esp32sim ByteUnit 模型不保留对 0x70/0x90 自动色寄存器的写入，自动色数值仅由 host 单测与源码对照覆盖，虚拟回读 `auto0/auto1` 为 0；模型也仅支持单 Unit/会话，级联双 Unit 总线未虚拟复验。
- 虚拟输入在会话创建时固定，未覆盖实时边沿变化、IRQ 引脚和 Unit 独立复位后的持久性；组件未使用 0xF0 落盘，Unit 单独复位后会回到其已保存模式直到 ESPHome 重启重写。

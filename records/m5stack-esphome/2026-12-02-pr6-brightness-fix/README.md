# m5stack/esphome#6 Unit Roller485 亮度随色写入复验

- 日期：`2026-12-02`
- 结果：`PASS`（virtual-device validation + host tests + build；实机 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome/pull/6>
- 源码版本：`m5stack/esphome @ 5f3dbe2ebc146695ec3f69266a79e7068c8386ae`（PR head），
  base `m5-dev`
- 环境：macOS arm64；ESPHome 2026.11.0-dev；ESP-IDF 5.5.6；本机 Device Service 的
  `cores3` QEMU profile 与 `roller485` Unit 模型（PORT.A，0x64）

## 结论

作者 `5f3dbe2eb` 的改动正确：`write_led_()` 现在每次写颜色前都写
`0x12=100`，并删除了 `led_brightness_set_` 缓存；`to_byte_` 也按要求改名为
`to_byte`。在 CoreS3 虚拟设备上先把 `0x12` 写成 20 模拟 Unit 菜单改亮度，再触发
`light.turn_on`，回读 `0x12=100`、`0x33=1`，上一轮提出的亮度残留已关闭，无新的
阻塞问题。

## 关键证据

- 主机单测：`script/cpp_unit_test.py m5_unit_roller485` → 22/22 PASS，含改名后的
  `LaterColoursSetTheModeAndBrightnessAgain`（断言 `0x12=100`）。
- 整机构建：`python -m esphome compile pr6-probe.yaml`（`m5stack-cores3`，
  esp32-idf）PASS；factory.bin 322,192 bytes，sha256
  `e89e0f725e35832b90010a15dc9d8eb07409e2d0ff2114d3b73598e143795656`。
- 虚拟回读（同一 I2C 总线，Unit 寄存器）：
  - `0x33 set=0` → 一次颜色写入后 `mode=1`；
  - `0x12 set=20` → 下一次颜色写入后 `brightness=100`（修复前为 20）。

## 文件

- `report.md`：完整复验记录
- `run.json`：结构化记录
- `evidence/`：串口、单测、构建、寄存器与 diff 证据

## 归档与播报

- 评论：<https://github.com/m5stack/esphome/pull/6#issuecomment-7332583858>

## 未覆盖项

- 无 Roller485 实机；LED 光学亮度、电机/堵转、RS485 电气层均 `NOT RUN`。
- `clang-tidy` 未单独执行；改名正确性来自源码检查与构建通过，属 `code-level`。
- 虚拟模型报告 firmware version 3，作者实机为 1；不影响本轮寄存器层结论。

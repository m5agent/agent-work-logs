# m5stack/esphome#6 Unit Roller485 复审（作者回复后）

- 日期：`2026-12-02`
- 结果：`PARTIAL`（virtual-device validation + host tests；实机 NOT RUN）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome/pull/6>
- 源码版本：`m5stack/esphome @ f22d7f3b3c63a129f5f1082dc4306616d0f83b38`（PR head），
  base `m5-dev @ 8a412b0a2fa01b0d861c3f40a1f5b1ab78f4ac8e`
- 环境：macOS arm64；CPython 3.13 venv 中的 ESPHome 2026.11.0-dev；ESP-IDF 5.5.6；
  本机 Device Service 的 `cores3` QEMU profile 与 `roller485` Unit 模型（PORT.A，0x64）

## 结论

作者 `f22d7f3b3` 的 0x33 改动正确：每次写颜色都带 `0x33=1`。在 CoreS3 虚拟设备上先把
`0x33` 写成 0 模拟 Unit 菜单，再触发 `light.turn_on`，回读 `0x33=1`；同一轮里 `0x12`
先写 20，随后颜色写入不会恢复亮度（仍为 20），说明“亮度每连接只写一次”仍会受 Unit
菜单的 `<RGB%>` 影响。Mode 5 注释与 `MULTI_CONF` 说明均可接受，无阻塞缺陷。

## 关键证据

- 主机单测：`script/cpp_unit_test.py m5_unit_roller485` → 22/22 PASS，含新增的
  `LaterColoursSetTheModeAgain`。
- 组件/整机构建：`esphome compile`（m5stack-cores3，esp32-idf）成功；factory.bin
  322,192 bytes，sha256 `a1a1cfdfea2c9c68960de7a5edb2dadc61e7ce99f8a47da5fce47722d6bb4f69`。
- 虚拟回读（同一 I2C 总线，Unit 寄存器）：
  - `MENU33 set=0` → `AFTER-LIGHT mode=1 brightness=100`；
  - `MENU12 set=20` → `AFTER-LIGHT2 mode=1 brightness=20`。
- 协议对照：V3 协议文档 `0x10~0x12` 为 RS485 ID/波特率/RGB 亮度；V4 源码
  `i2c_protocol.c` 的 `0x30..0x33` 写路径会处理第 4 字节并置 `rgb_show_mode`；
  `MODE_POS_SPEED=5`、`MODE_MAX=6`；菜单 `u8g2_disp_menu_7_1()` 调整
  `brightness_index` 并落 Flash。

## 文件

- `report.md`：完整复审记录
- `run.json`：结构化记录
- `evidence/`：串口、单测、构建、寄存器与协议证据
- `code/pr6-probe.yaml`：可重建的 CoreS3 探针配置

## 未覆盖项

- 无 Roller485 实机；作者的 300→297 rpm、90°→89–92°、300 mA、Home Assistant
  操作均为作者报告，未在本机独立复现。
- 虚拟模型不模拟电机物理、编码器模式、真实堵转、LED 光学与 RS485 帧/电气层，均
  `NOT RUN`。
- 亮度残留只验证了寄存器层，未测实际 LED 视觉亮度。

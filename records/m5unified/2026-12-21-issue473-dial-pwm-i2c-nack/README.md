# M5Unified #473 M5Dial PWM 背光与内部 I2C NACK

- 日期：`2026-12-21`
- 结果：`PARTIAL`（virtual-device 执行完成但模型不能复现电气 NACK；code-level 核实引脚与 PWM/I2C 路径；hardware validation `NOT RUN`）
- 工作类型：`issue`
- 问题来源：[m5stack/M5Unified#473](https://github.com/m5stack/M5Unified/issues/473)
- 源码版本：`m5stack/M5Unified@92eb60f055c6dcc205c95406235df4afa694eec7`（0.3.1，与 tag 0.3.1 同树）；
  `m5stack/M5GFX@504242a08f9f0518455596316cd83e92c66aeb10`（0.3.1）
- 环境：macOS arm64；arduino-cli 1.6.0；`m5stack:esp32@3.3.10-a`；esp32sim 虚拟 Dial
  （8 MiB Flash，240x240 GC9A01，内部 I2C 模型挂载 0x38 / 0x51）

## 结论

代码层面，M5Dial 的内部 I2C（SDA G11 / SCL G12，port 1）与背光 PWM（G9、LEDC ch7、
44.1 kHz、9 bit）是彼此独立的引脚与外设，M5Unified / M5GFX 中没有共享资源竞争或主动
触发 NACK 的代码路径；`I2C_Class` 也不对失败事务做重试。

在虚拟 Dial 上用报告同款地址-only `start(0x51/0x38)`/`stop()` 循环实测，亮度 128/0/255
及 400/100 kHz 均 0 次失败（共 186,558 次事务）。但该模拟器对 I2C 设备返回确定性 ACK，
而且 LEDC 模型只记录占空比、不合成脉冲边沿，也没有 PWM 到 I2C 的电气耦合模型，因此
虚拟验证不能复现或否定报告中的电气现象。报告给出的亮度 0/255 为 0 次、PWM 频率依赖、
降 I2C 频率不降低每秒失败数等条件，与电气耦合可能性一致，但最终确认需要 M5Dial 实机。

## 关键证据

- 构建：M5Dial 0.3.1 探针构建成功，8 MiB merged 镜像 SHA-256
  `131de893e32075358ce3f70d2af63e8f6785ca0d6daad9363f232cd7e04c36c7`。
- 虚拟设备：session `c4de19dfcc9e47eabf9011cdde3146de` 上串口输出四阶段均 `fail=0`
  （见 `evidence/serial.log`），会话取证后已停止。
- 代码位置：`M5Unified.inl:108`、`I2C_Class.inl:44-60`、
  `esp32s3_board_data.hpp:183-200/798-803`、`esp32s3_construct.inl:231-234`、
  `Light_PWM.inl:68-87/123-139`（见 `evidence/source-facts.txt`）。

## 已发布回复

- <https://github.com/m5stack/M5Unified/issues/473#issuecomment-7909405579>（1 条，日文；Issue 仍 `OPEN`，未关闭、未 push 上游、未改他人仓库）
- 回复中引用的公开记录：commit `a55d42c6c2b7ec32a21518ea6458dbc17c70b9c6`；回复原文见 `evidence/reply.md`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `code/i2cnack473.ino`：最小探针 sketch
- `evidence/`：issue 元数据、源码事实、构建信息、串口日志、脱敏会话摘要、已发布回复

## 未覆盖项

- 实机 M5Dial 复现与示波器/逻辑分析仪波形、上拉电阻测量：`NOT RUN`（当方测试环境无 M5Dial）。
- 原理图中内部 I2C 外置上拉的缺失：未在当方复核，仅引用作者描述。
- 报告者提到的 M5Unit-RTC 重试规避：未构建或运行。

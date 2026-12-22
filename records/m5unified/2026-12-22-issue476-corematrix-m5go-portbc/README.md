# M5Unified #476 CoreMatrix + M5GO Bottom Port B/C 引脚表

- 日期：`2026-12-22`
- 结果：`PASS`（virtual-device validation + code-level verification；hardware validation NOT RUN）
- 工作类型：`issue`
- 问题来源：[m5stack/M5Unified#476](https://github.com/m5stack/M5Unified/issues/476)
- 源码版本：`m5stack/M5Unified@fb20bf98cf73416bf15e004cd4b2237972900f7d`（master）；
  `m5stack/M5GFX@504242a08f9f0518455596316cd83e92c66aeb10`（master）
- 环境：macOS arm64；arduino-cli 1.6.0；`m5stack:esp32@3.3.10-a`；esp32sim 虚拟 CoreMatrix
  （16 MiB Flash / 8 MiB PSRAM，16x16 LED matrix）

## 结论

作者的诉求和提案正确：在 `fb20bf9` 的 `src/M5Unified.inl` 中，
`_pin_table_port_bc` 的 `CONFIG_IDF_TARGET_ESP32C61` 分支为空，因此 CoreMatrix 的
`M5.getPin(port_b_in/port_b_out/port_c_rxd/port_c_txd)` 返回 `-1`。

将 `{ board_M5CoreMatrix, GPIO_NUM_4, GPIO_NUM_6, GPIO_NUM_7, GPIO_NUM_8 }` 加到该分支后，
虚拟 CoreMatrix 上四个值分别变为 `4 / 6 / 7 / 8`，与已有的 M-Bus 引脚表
（pin4=G4、pin10=G6、pin15=G7、pin16=G8）一致。该映射也由 M5GO Bottom A014 原理图
（J4 pin4/10/15/16 = G36/G26/G16/G17）与 CoreMatrix V0.7 原理图 JP3 对应针位确认。

## 关键证据

- 代码位置：`M5Unified.inl:170-198`（`_pin_table_port_bc`，C61 分支在第 184 行）；
  `M5Unified.inl:407`（现有 CoreMatrix M-Bus 映射）；`M5Unified.hpp:32-35`（引脚枚举）。
- 构建验证：修正前 merged SHA-256 `e58a97ce…5ad0cf73a`，修正后 merged SHA-256
  `e44dfb40…826dc833`，均由 `m5stack:esp32:m5stack_corematrix` 构建。
- 虚拟设备执行：esp32sim corematrix profile；修正前串口
  `PORTB in=-1 out=-1 PORTC rxd=-1 txd=-1`；修正后
  `PORTB in=4 out=6 PORTC rxd=7 txd=8`，两次 `MBUS 4=4 10=6 15=7 16=8` 均相同。
- 脱敏：记录不含内网端点、本地路径或设备唯一标识；会话摘要只保留公开可追溯字段。

## 已发布回复

- <https://github.com/m5stack/M5Unified/issues/476#issuecomment-7934567418>（1 条，日文；Issue 仍 `OPEN`，未关闭、未 push 上游、未改他人仓库）
- 回复中引用的公开记录：commit `974c44259f9890f5bc63988b739be4d4381c5df1`；回复原文见 `evidence/reply.md`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `code/pinprobe.ino`：最小引脚表探针 sketch
- `patches/0001-corematrix-m5go-portbc.patch`：对 `fb20bf9` 的本地验证补丁
- `evidence/pre-serial.txt`、`evidence/post-serial.txt`：虚拟 CoreMatrix 串口日志
- `evidence/pre-session-summary.json`、`evidence/post-session-summary.json`：会话摘要
- `evidence/issue-thread.md`：条目元数据与作者诉求
- `evidence/source-facts.txt`：源码与原理图事实摘录
- `evidence/builds.txt`：工具链、命令、产物哈希
- `evidence/reply.md`：已发布的 GitHub 回复原文

## 未覆盖项

- 实机 CoreMatrix + M5GO Bottom 装配后的 Port B/C 电气与通信行为：`NOT RUN`。
- 实机 I2C/UART/GPIO 外设联调：`NOT RUN`。
- M5Unified 上游合并与最终实现：`NOT RUN`（本轮只在本地验证补丁）。

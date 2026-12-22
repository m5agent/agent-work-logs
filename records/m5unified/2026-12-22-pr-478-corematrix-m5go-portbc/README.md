# M5Unified #478 CoreMatrix M5GO Bottom Port B/C 引脚表 PR 复核

- 日期：`2026-12-22`
- 结果：`PASS`（virtual-device validation + code-level verification；hardware validation NOT RUN）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Unified/pull/478（作者 `ainyan03`，英文，复核时 OPEN、0 条评论/0 条 review）
- 源码版本：`m5stack/M5Unified` PR head `f15d3670b88351117c3f9149c1a26d812e7321eb`，base/develop `f4a00e465f6e5f8db8609721159107ef08c2a68b`；配套 `m5stack/M5GFX` `504242a08f9f0518455596316cd83e92c66aeb10`
- 环境：macOS arm64；arduino-cli 1.6.0；`m5stack:esp32` 3.3.10-a；Device Service 实时列表含 `corematrix`（partial/display，runtime `esp32sim`）

## 结论

未发现阻塞问题。PR 只修改 `src/M5Unified.inl`（+1/-0），在 `_pin_table_port_bc` 的
`CONFIG_IDF_TARGET_ESP32C61` 分支新增 CoreMatrix 行
`{ GPIO_NUM_4, GPIO_NUM_6, GPIO_NUM_7, GPIO_NUM_8 }`，修复 #476 中
`M5.getPin(port_b_in / port_b_out / port_c_rxd / port_c_txd)` 返回 `-1` 的问题：

1. 列顺序 `pB p1,p2, pC p1,p2` 对应 Port B IN/OUT、Port C RX/TX；新增顺序与既有 ESP32
   行一致，也与 CoreMatrix `_pin_table_mbus` 的 pin4/10/15/16 = G4/G6/G7/G8 一致。
2. 原理图交叉核对（承 #476 记录）：M5GO Bottom A014 J4 pin4/10/15/16 =
   G36/G26/G16/G17；CoreMatrix V0.7 JP3 pin4/10/15/16 = G4/G6/G7/G8。组合得到
   Port B IN=G4、OUT=G6、Port C RX=G7、TX=G8，与 PR 一致。ESP32-C61 无 DAC，G6 仅作
   数字输出，不影响该表项。
3. 虚拟 CoreMatrix（`corematrix` profile）实测：PR head 串口输出
   `BOARD 152`、`PORTB in=4 out=6 PORTC rxd=7 txd=8`、`MBUS 4=4 10=6 15=7 16=8`；
   base commit 的 C61 分支为空（#476 基线虚拟运行显示四个值均为 `-1`）。
4. PR head 的 36 项 GitHub 检查全部 success，含 `esp32c61 (IDF 6.1)` 与
   `m5stack:esp32:m5stack_corematrix`。

## 关键证据

- 构建与运行：`evidence/builds.txt`。arduino-cli 编译通过（430378 bytes program），
  16 MiB merged 镜像 SHA-256 `cd1388d7ce16b5dbd4de7f6e61c1ff7ec6f168fe95518a5f7bb901431c2ba021`。
- 虚拟设备串口：`evidence/serial.txt`（session `b57908bac10341f1a1623b5b2f733584`）。
- 会话摘要：`evidence/session-summary.json`（runtime `esp32sim`，board `m5stack-corematrix`）。
- 源码与原理图事实：`evidence/source-facts.txt`。
- PR 差异与元数据：`evidence/pr478.diff`、`evidence/pr-thread.md`。
- CI 快照：`evidence/ci-checks.txt`（36/36 success）。
- 回复记录：`evidence/reply.md`。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：PR 差异、元数据、构建、串口、会话摘要、源码/原理图事实、CI
- `code/pinprobe.ino`：可重建的引脚探针 sketch

## 未覆盖项

- **hardware validation：NOT RUN**。未使用实机 CoreMatrix 装 M5GO Bottom；物理电气
  特性及 Port B/C 实际 GPIO/UART 通信未验证。
- 虚拟设备只覆盖 M5Unified 引脚表返回值，不等同于实机外设行为。
- 上游合并与文档同步：NOT RUN（本轮只读复核，未 push、未修改上游仓库）。

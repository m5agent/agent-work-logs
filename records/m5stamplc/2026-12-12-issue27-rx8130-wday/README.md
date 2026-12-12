# M5StamPLC #27：RX8130 weekday 寄存器按 BCD 读写（虚拟设备复现 + 修复验证）

- 日期：`2026-12-12`
- 结果：`PASS`（virtual-device validation；hardware validation `NOT RUN`）
- 工作类型：`issue`
- 条目：[m5stack/M5StamPLC#27](https://github.com/m5stack/M5StamPLC/issues/27)，作者 tmschutter，
  英文，OPEN，复核时 0 条评论
- 源码：M5StamPLC `v1.2.1`（`src/utils/rx8130/rx8130.cpp`，sha256
  `4edc8f42…d13fb9`，与 `main` 同内容）；虚拟设备 runtime `esp32sim` 板级模型
  `m5stack-stamplc`（按 M5StamPLC 1.2.1 `pin_config.h` 接线，RX8130 在 0x32）

## 结论

1. **问题成立。** RX8130CE 的 `WDAY`（0x13）是日历寄存器里唯一的非 BCD 字段：7 位 one-hot，
   bit0=周日…bit6=周六，且硬件在跨日时把这位置左移一位。`rx8130.cpp` 对该字段也套用了
   `dec2bcd()` / `bcd2dec()`，所以 `tm_wday=5` 实际写入 `0x05`（周日+周二两个位），
   跨日后硬件移位成 `0x0A`，`bcd2dec()` 解出 10，与报告完全一致（正确应为周六=6）。
2. **写入、读取、溢出回写三处都要改。** `setTime()` 第 104 行、`getTime()` 第 125 行、
   以及月末/年末修正回写 `dateRegs[4]` 第 170 行都用了 `dec2bcd(time->tm_wday)`。
3. **修复已被虚拟设备验证。** 改成写入 `1 << (tm_wday & 7)`、读取取最低置位的位号后，
   同一固件在同一虚拟板上的输出为 `0x20 → 5`、跨日 `0x40 → 6`；未打补丁时为
   `0x05 → 5`、跨日 `0x0A → 10`。这是同一实现路径（库自带 `RX8130_Class` + 板级 I2C
   0x32）的前后对照，不是纯代码推断。
4. **建议在库内修，而不是让用户自己绕过。** 补丁见 `patches/0001-fix-rx8130-wday-onehot.patch`，
   只动 weekday 的编解码，不影响 BCD 寄存器与月末修正逻辑。

- 已发布回复：<https://github.com/m5stack/M5StamPLC/issues/27#issuecomment-7661707453>（1 条英文评论，全文见 `evidence/reply.md`；issue 保持 OPEN，未 push、未改他人仓库）。

## 关键证据

- `evidence/issue-27.json`：条目状态、作者、0 评论、正文原文。
- `evidence/source-rx8130-v1.2.1.txt`：v1.2.1 的 `setTime()` / `getTime()` / 回写片段与文件 sha256。
- `evidence/serial-before-fix.txt`：未修改库的完整串口输出（A/B 两阶段）。
- `evidence/serial-after-fix.txt`：打补丁后的同一探针输出。
- `evidence/build-before-fix.log`、`evidence/build-after-fix.log`：两次 arduino-cli 构建摘要。
- `evidence/environment.json`：Device Service 机型/运行时、工具链版本、固件 artifact 与
  firmware SHA256、会话 id、逐条观测。
- `patches/0001-fix-rx8130-wday-onehot.patch`：已用 `git apply --check` 在 v1.2.1 文件上验证。
- `code/`：可重建的探针 sketch 与构建/运行步骤。

## 未覆盖项

- **hardware validation：`NOT RUN`。** 设备测试中心没有 StamPLC 实机，未验证 VBAT 备份域、
  断电保持与真实跨日；`tm_wday` 的正确性只在虚拟 RTC 上观测。
- **跨日来自模拟 RTC 的虚拟时钟**，不是真实晶振计时；不覆盖 STOP 位、备份电池切换等电源行为。
- **整库 sketch 未跑通最新核心。** `M5StamPLC.cpp` 在 arduino-esp32 3.3.13 下因 esp-modbus
  新 API（`mbc_slave_set_descriptor()` / `mbc_slave_start()` 需要 ctx）编译失败，与本 bug 无关；
  因此探针只编译了 `src/utils/rx8130` + `pin_config.h`，RTC 代码本身逐字节未改。
- **反向兼容：`REVIEW`。** 未验证下游是否有人把 `tm_wday` 当作已编码值依赖；修正后
  `getTime()` 的返回值语义变为标准 `struct tm`（0=周日），与现状（前 10 个值巧合一致）不同。

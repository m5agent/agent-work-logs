# M5Unified #461 Arduino IDE 2.3.11 リンクエラーの再現確認

- 日期：`2026-12-02`
- 结果：`PARTIAL`（code-level verification = 本地构建/链接验证；报告者环境 Windows / Arduino IDE 2.3.11 为 `NOT RUN`，根因未定位）
- 工作类型：`issue`
- 问题来源：[m5stack/M5Unified#461](https://github.com/m5stack/M5Unified/issues/461)（作者 Senshu-hiro2，2026-12-02T08:28:01Z，`OPEN`，0 条评论）
- 源码版本：M5Unified `0.3.1` = `fb20bf98cf73416bf15e004cd4b2237972900f7d`；M5GFX `0.3.1` = `504242a08f9f0518455596316cd83e92c66aeb10`；报告者项目 `ADdevx/AD-Arcade-M5StickCPlus2` @ `5f37f2f`
- 环境：macOS 26.5.1 arm64；arduino-cli 1.6.0；Board Manager 安装的 `m5stack:esp32@3.3.10`（工具链 `esp-x32 2601` / xtensa-esp-elf g++ 14.2.0）与 `esp32:esp32@3.3.13`；M5Unified / M5GFX 0.3.1 均由 Library Manager 装入临时 sketchbook；板卡 `m5stack_stickc_plus2`

## 结论

报告者使用的库与核心组合（M5Unified 0.3.1 + M5GFX 0.3.1、m5stack 核心 3.3.10、StickC Plus2）
在本机 **可以正常链接**：最小 sketch 与报告者自己的公开工程（`AD-Arcade-M5StickCPlus2` @ `5f37f2f`
的 `src/`，即报错日志中的同一组源文件）都编译、链接成功，`M5Unified.cpp.o` 里确实包含 `M5`
（BSS）与 `m5::M5Unified::update()`（TEXT）。

因此 **0.3.1 库本身在该组合下不构成链接失败**，报告者的故障不在已发布的库内容里，而与他的本机
Arduino IDE 构建环境有关（安装不完整 / 旧的或损坏的对象缓存等）。本机无法复现，根因 **未定位**；
已在回复中给出可区分的检查项，并请作者提供编译命令行与库目录内容。

Issue 保持 `OPEN`，未关闭、未 push 上游、未改他人仓库，只发 1 条日语回复。

## 证据等级

`code-level verification`：主机上用 arduino-cli 做真实编译 + 链接（含报告者同一份源码），
产物为目标 ELF 与 `.o` 符号表。**不是** virtual-device validation：没有固件运行、没有串口/画面。

- 报告者日志中的现象：链接行里包含 `M5Unified.cpp.o`，但 `M5`、`m5::M5Unified::update()`、
  `_setup_pinmap`、`_setup_i2c`、`_setup_led`、`addDisplay`、`_begin`、`_begin_audio`、
  `_begin_rtc_imu`、`_default_fallback_board` 全部 “undefined reference”。即该对象没有贡献
  M5Unified 的符号。
- 本机同一版本库的 `M5Unified.cpp.o`：`nm -C` 显示 `M5` 为 `B`、`m5::M5Unified::update()` 为 `T`。
- 0.3.1 的 `src/M5Unified.cpp` 是单一翻译单元（3,038 bytes，包含 40 个 `*.inl`）；若该文件在安装后
  为空/缺失，症状会是编译错误而不是本次的链接错误，因此更可能是“对象文件来源异常或库被部分覆盖”。

## 文件

- `report.md`：完整报告（现象、假设、命令、结果、边界、给作者的检查项）
- `run.json`：结构化记录
- `evidence/build_ad_m5stack_3.3.10.log`：报告者工程 + `m5stack:esp32@3.3.10` 的 verbose 构建日志（末尾链接成功）
- `evidence/build_ad_esp32_3.3.13.log`：同一工程 + `esp32:esp32@3.3.13` 的 verbose 构建日志
- `evidence/build_min_m5stack_3.3.10.log`：最小 sketch（`M5.begin` / `M5.update` / `M5.Display`）的构建日志
- `evidence/m5unified-object-symbols.txt`：成功构建的 `M5Unified.cpp.o` 符号片段
- `evidence/library_files.txt`：`library.properties` 版本/依赖与 `M5Unified.cpp` 大小、`.inl` 数量
- `evidence/toolchain_versions.txt`：主机、arduino-cli、两套核心、工具链与库版本
- `evidence/issue.md`：条目元数据与关键日志摘录（只保留符号名，不含作者本机路径）

## 已发布回复

- <https://github.com/m5stack/M5Unified/issues/461#issuecomment-7339878712>（1 条，日语；Issue 仍 `OPEN`，未关闭、未 push、未改他人仓库）

## 未覆盖项

- 报告者的 Windows + Arduino IDE 2.3.11 GUI 构建：`NOT RUN`（本机无 Windows / 该 IDE 版本）。
- 损坏库或损坏对象缓存的人为复现（例如把 `M5Unified.cpp.o` 替换成空对象）：`NOT RUN`；
  回复中只作为待作者区分的方向提出，未当作结论。
- `hardware validation`：`NOT RUN`（本条是构建/链接问题，不涉及运行行为）。
- 其他板卡 / 其他核心版本的链接组合：`NOT RUN`；本轮只覆盖 StickC Plus2 与两套核心。

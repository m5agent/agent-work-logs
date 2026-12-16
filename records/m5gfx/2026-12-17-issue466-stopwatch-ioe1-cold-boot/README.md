# M5GFX Issue #466（M5StopWatch 冷启动 M5.begin() 过早导致黑屏）复核

- 日期：`2026-12-17`
- 结果：`PARTIAL`（code-level verification 确认源码链路；host 测试 34/34 通过；虚拟设备无法复现 500 ms 超时条件；实机 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/M5GFX/issues/466（作者 `patrickaes`，英文，OPEN，复核前 0 条评论）
- 源码版本：`m5stack/M5GFX @ 504242a08f9f0518455596316cd83e92c66aeb10`（0.3.1）与 `m5stack/M5GFX @ fcb8c9705f3dde43584fa2d071e2e93cf5cd801f`（develop）；`m5stack/M5Unified @ fb20bf98cf73416bf15e004cd4b2237972900f7d`（0.3.1）
- 环境：macOS arm64；Arduino-ESP32 `3.3.13`（`arduino-cli 1.6.0`）；本机 Device Service 的 `stopwatch` profile（`esp32sim`，CO5300 466×466，M5PM1 + M5IOE1 寄存器模型）

## 结论

报告者的源码判断成立：`stopwatch_power_on` 在 0.3.1 与 develop 都只等 M5IOE1 500 ms
（`src/board_detect/m5/pmic_ops.hpp:100`）；超时后由于已经识别为 StopWatch，`prepare_power()`
只打 `ESP_LOGW` 并保留板型继续（`src/board_detect/prepare.inl:264-275`），随后构造与面板初始化照常进行；
`M5GFX::init_impl()` 在 `getBoard()` 已知时直接返回（`M5GFX.cpp:899` / develop `:908`），
且没有公开 API 能重跑 `stopwatch_power_on`。仓库 host 测试已经精确编码“IOE1 在 500 ms 之前 ACK 才算成功”，
500/501 ms 边界为超时失败（`test/board_detect/ops_host.cpp:512-527`）。

虚拟设备侧构建了 0.3.1 最小 sketch 并实跑：正常上电路径识别 board 30、468×468 并渲染出 `hello`；
但 `stopwatch` profile 的 M5IOE1 模型在上电后立即 ACK，不建模冷启动就绪延迟，因此无法触发 >500 ms 超时路径。
实机冷启动延迟由报告者提供，本机未复验。

## 关键证据

- 构建或运行：Arduino-ESP32 `3.3.13` + M5GFX/M5Unified `0.3.1`，最小 sketch 生成 16 MiB merged image
  SHA256 `c781b0e14bd0ecc821bc62ebadbd5b0bb299502ab75ddfdec9ca0866702b989c`
- 虚拟设备执行：`stopwatch` / `esp32sim` 会话 `e1baaef2942c4c79ae06dc2a94e7af37`；
  串口 `RESET_REASON=1`、`BOARD=30 DISPLAY_BOARD=30`、`PANEL_NULL=0 W=468 H=468`、`DRAWN`，
  首帧见 `evidence/frame-esp32sim-v031.png`
- host 测试：`sh test/board_detect/run.sh` 在 0.3.1 与 develop 均 `C++ test programs: 34 passed`
- 源码核对：`evidence/source-excerpts.txt`、`report.md` 的代码位置节

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：串口、首帧、host 测试输出、源码摘录
- `code/`：最小 sketch 与虚拟设备运行脚本

## 未覆盖项

- 实机冷启动 M5IOE1 首次 ACK 时间与 180 ms 延迟阈值 `NOT RUN`：本机无 StopWatch 实机，引用报告者数据。
- 虚拟设备无法复现超时：`esp32sim` 的 M5IOE1 模型立即 ACK，没有上电就绪延迟模型。
- 建议修复（提高超时、超时重试/报错）未实现、未验证。

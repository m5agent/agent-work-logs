# StackChan #143 Pomodoro 输入门跨关闭/重开复验

- 日期：`2026-12-29`（评论与提交时间为 `2026-12-28T17:42Z` / `2026-12-28T17:42:23Z`）
- 结果：`PARTIAL`（原子性/清理逻辑为代码级；关闭态输入门回归路径在虚拟设备通过）
- 工作类型：`pr_review`
- 问题来源：[m5stack/StackChan#143](https://github.com/m5stack/StackChan/pull/143)（作者 gianpaj，只读复验）
- 源码版本：`4f7e30ea5396f7da0220b8a8e9c41247e9992e52`（PR head），base `1f49cfe8a7e77130f996eaeeeef251fe644f9d7e`
- 环境：macOS arm64；ESP-IDF v6.1；本机 Device Service 的 `stackchan` profile（esp32sim，ESP32-S3，16 MiB Flash，ILI9342 320x240，BMI270 已建模）

## 结论

维护者 Forairaaaaa 在上轮要求把 `_accept_input` 改为原子变量，并在 `onOpen()` 中先清理
`_reset_requested` / `_toggle_requested` 再开启输入。作者在 `4f7e30e` 完成了这两点。

- **代码级（`REVIEW`）**：`_accept_input` 改为 `std::atomic<bool>`（`app_pomodoro.h:52`），
  `onClose()`（`app_pomodoro.cpp:221`）、IMU 回调（`:172-176`）和点击回调（`:293-297`）均用原子
  读写；`onOpen()` 在设置 `_accept_input=true` 前清理两个 pending 标志（`:156-159`）。
  `Signal::disconnect()` 与 `emit()` 共用互斥锁，关闭时不会遗留旧 IMU 回调；清除后到启用前
  也没有仍存活的输入回调。
- **虚拟设备（`PASS`，仅回归路径）**：构建 `4f7e30e` 并在 `stackchan` profile 运行；打开
  POMODORO 启动 Focus `24:59`，回启动器关闭后注入两次摇动（串口两次 `HAL-IMU Shake Detected!`），
  重新打开显示 `24:26` `Focus`，计时未被后台摇动重置。
- **构建与宿主测试**：固件构建成功，app `3,791,344 B`（`0x39d9f0`），assets `2,455,981 B`；
  宿主测试 3/3 通过（`motion_math_test`、`pomodoro_test`、`reply_audio_metrics_test`）。
  这些测试没有覆盖这两个新标志的关闭/重开路径。

`4f7e30e` 的精确关闭窗口竞态（原子性本身与 pending 清理）无法通过 HTTP 注入稳定制造：
输入请求串行，关闭后旧视图回调和 IMU 订阅都已摘除。因此该部分只作代码级结论，没有运行时
复现，也没有把它当作 virtual-device 证据。

## 关键证据

- 构建：`evidence/build-summary.txt`
- 宿主测试：`evidence/host-ctest.txt`
- 串口关键事件：`evidence/serial-summary.txt`
- 虚拟设备画面：`evidence/01-boot.png`、`03-pomodoro-open.png`、`04-focus.png`、
  `06-launcher-after-close.png`、`07-reopened-after-shake.png`
- 崩溃诊断：`evidence/crash-summary.json`（`panic: null`、`panic_count: 0`、一次 `POWERON`）

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：构建/测试摘要、串口摘要、截图、崩溃诊断摘要

## 未覆盖项

- 关闭/重开瞬间竞态的运行时复现：`NOT RUN`；仅代码级与静态路径分析。
- 实机 StackChan/CoreS3：`NOT RUN`。
- 声学提示音、伺服、LED、8° 偏摆、完整 25/5/15 周期、AI.AGENT 扬声器争用：本轮未复测。

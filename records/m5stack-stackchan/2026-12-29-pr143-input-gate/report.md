# StackChan #143 Pomodoro 输入门跨关闭/重开复验报告

## 背景

维护者 Forairaaaaa 在 [评论](https://github.com/m5stack/StackChan/pull/143#issuecomment-7976253295)
指出：`AppPomodoro::onClose()` 在断开 IMU 回调、获取 LVGL 锁之前写普通 `bool _accept_input = false`，
IMU 任务可能同时读取它；并要求把 `_accept_input` 改为原子变量，同时在 `onOpen()` 启用输入前
清除残留的 reset/toggle 请求。

作者 gianpaj 在 `4f7e30e` 回复已修复，宿主测试与固件构建通过。本轮只读复验该提交，不改作者
分支、不 push、不关闭 PR。

## 源码核对

- `app_pomodoro.h:52`：`std::atomic<bool> _accept_input{false};`；`:66-67` 的
  `_toggle_requested` / `_reset_requested` 原本就是原子变量。
- `app_pomodoro.cpp:156-159`：`onOpen()` 先 `_reset_requested.store(false)`、
  `_toggle_requested.store(false)`，再 `_accept_input.store(true)`。
- `app_pomodoro.cpp:172-176`：IMU 回调仅在 `_accept_input` 为真且事件为 `Shake` 时写
  `_reset_requested`；`:293-297` 的点击回调同样先检查 `_accept_input` 再写 `_toggle_requested`。
- `app_pomodoro.cpp:217-236`：`onClose()` 先原子写 `_accept_input=false`，再断开 IMU 订阅，
  最后在 LVGL 锁内销毁视图。
- `components/smooth_ui_toolkit/src/tools/event/signal.hpp:25-55`：`emit()` 持有互斥锁调用回调，
  `disconnect()` 同样需要该锁。因此 `onClose()` 的 `disconnect()` 返回后不会仍有旧 IMU 回调在跑；
  `onOpen()` 的清理发生在新回调连接之前，没有生产者能在清理与启用之间重新置位。

结论：改动与维护者要求一致，生命周期顺序自洽。没有发现新的阻塞问题。

## 构建与环境

| 项 | 值 |
| --- | --- |
| 主机 | macOS arm64 |
| 工具链 | ESP-IDF v6.1 |
| 目标 | esp32s3，16 MiB Flash，`ota_0` + 4 MiB `assets` |
| 源码 | `4f7e30ea5396f7da0220b8a8e9c41247e9992e52`（PR head，含 merge main `4e59634`），base `1f49cfe8` |
| app | `0x39d9f0`（3,791,344 B） |
| assets | 2,455,981 B |
| 合并镜像 | 12,941,741 B，SHA256 `ca26ff5df4a2442ffaad859d69440b6eb80c3e475b55da7d4591d9095f660035` |
| 虚拟设备 | 本机 Device Service `stackchan` profile：esp32sim，ESP32-S3，ILI9342 320x240，BMI270 已建模 |

构建成功；修改的 `app_pomodoro` 文件无告警。宿主测试 `ctest` 3/3 通过（合并 #140 后新增
`reply_audio_metrics_test`）。测试列表中没有针对 `_accept_input` 原子性或 pending 清理的用例。

## 虚拟设备运行

在 `stackchan` profile 创建会话运行合并镜像 `4f7e30e`：

1. 启动后跳过初始设置，启动器向右翻页到 `POMODORO`（番茄图标，位于 `DANCE` 与 `SETUP` 之间），
   打开应用显示 `25:00`。
2. 点击面部启动，画面显示 `24:59`、`Focus`，第一颗轮次点橙色（`04-focus.png`）。
3. 上滑呼出 Home 按钮并点击，回到启动器；串口出现 `[POMODORO] on close` 与 `[Launcher] on open`。
4. 在启动器期间通过 `/machine/bmi270` 改变 `accel-z`（±12，间隔 180 ms，共 5 次）制造摇动。
   串口出现两次 `[HAL-IMU] Shake Detected!`，期间没有 `[POMODORO]` 手势/复位日志。
5. 重新打开 `POMODORO`，串口出现 `[POMODORO] on open`；画面显示 `24:26`、`Focus`，计时延续，
   不是 `25:00` Idle（`07-reopened-after-shake.png`）。

`crash-summary.json`：`panic: null`、`panic_count: 0`、`task_watchdog_reports: 0`、一次
`POWERON`，无重启。

## 证据等级与边界

- `virtual-device validation`：仅证明关闭后在启动器期间的摇动不重置后续会话的计时，
  以及 `4f7e30e` 在虚拟 profile 上可启动、打开和重开 Pomodoro。
- `code-level verification`：`_accept_input` 原子化、`onOpen()` 清理 pending 标志、与
  `Signal` 锁顺序组成的关闭/重开竞态修复。该精确竞态未在运行时复现：HTTP 注入是串行的，
  且关闭后旧视图与 IMU 订阅已经摘除，无法在毫秒窗口内确定性地触发并发读写或残留回调。

## 未覆盖项

- 关闭/重开瞬间竞态的运行时复现：`NOT RUN`。
- 实机 StackChan/CoreS3：`NOT RUN`。
- 提示音声学、伺服/头部动作、RGB 灯、8° 偏摆、完整 25/5/15 周期、AI.AGENT 扬声器占用：本轮
  未复测（与前几轮相同，本 profile 无扬声器 PCM 采集）。

## 风险与回滚

本轮未修改作者仓库、未修改本机服务配置；虚拟会话已停止并释放。

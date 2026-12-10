# StackChan #143 第四轮复验报告

## 背景

维护者 Forairaaaaa 在 2026-12-10 提出两个边界情况：

1. 焦点计时到 00:00 时点击，界面停在 `00:00` 暂停；
2. 后台提示音播放期间离开 Setup 的麦克风测试，扬声器会被提前关闭。

作者随后推送：

- `0bb9023 fix: end an expired Pomodoro phase before input`；
- `79330a1 fix: share speaker ownership between chime and mic test`；
- 以及更早的 `a2ccc37 feat: wait for a nod before focus after a break`（短休结束后下一工作相等点头或点击）。

本轮只读复验 `79330a1`，不回改作者分支、不关闭 PR。

## 代码核对

### 到期与输入顺序（`0bb9023`）

`AppPomodoro::onRunning()` 现在先调用 `play_phase_chime(_session.tick(now))`，再
`handle_input(now)`，最后取一次 snapshot（`app_pomodoro.cpp:185-188`）。`tick()` 只在
`Running` 且 `time_reached(now, deadline)` 时推进相位，`handle_input()` 的 toggle/skip
因此落在新相位上。到期后的第一次 tick 会置 `phase_ended`，提示音只响一次。

`pomodoro_test.cpp` 新增 `expiring.tick(1000); expiring.toggle(1000); tick(1000)` 的顺序用例，
断言下一相为 `ShortBreak`、暂停、剩余 100 ms、完成轮次为 1。这个用例复刻了应用的调用顺序，
但不是应用层线程/输入队列的集成测试。

### 短休结束等待（`a2ccc37`）

`PomodoroSession::advance()` 处理 `ShortBreak` 时不再 `begin(Work)`，而是设置为
`Work`、`Paused`、`duration_ms = remaining_ms = work_ms`，并把 `deadline_ms` 留在边界
（`pomodoro_session.cpp:73-80`）。`tick()` 随即因 `run != Running` 退出循环，所以短休结束后
工作相保持完整时长等待输入。`phase_text()` 对「暂停 + 工作相 + 剩余等于总时长」显示
`Nod to focus`（`app_pomodoro.cpp:45-50`）。

对应的行为取舍：从暂停的等待态 `skip()` 会进入短休、不计点；从短休 `skip()` 则立即开始工作相
（`pomodoro_session.cpp:161-164`），作者在提交说明中已写明。

### 扬声器所有权（`79330a1`）

`firmware/main/hal/audio.cpp` 引入 `SpeakerOwner {None, Chime, MicTest}` 和
`_speaker_owner` 原子变量：

- `playPcm()` 先 CAS 抢 `Chime`，失败打印 `speaker busy, pcm dropped` 并返回；输出已被
  AI.AGENT 占用时释放 owner 并丢弃（`:224-231`）；
- `startMicTest()` 在分配缓冲后循环等待 `MicTest` owner（20 ms 间隔，`:87-89`），因此提示音
  播放时开始录音会等它结束；
- `clearupMicTest()` 只在 owner 不是 `Chime` 时关闭输出，并在最后把 `MicTest` 释放
  （`:199-209`）；
- `_pcm_task()` 播完 `EnableOutput(false)` 后释放 owner（`:47-55`）。

状态机在代码上自洽：提示音与麦克风测试互斥，cleanup 不会替提示音关输出，提示音在麦克风测试
期间被丢弃而不是截断。唯一的非阻塞风险是等待循环没有超时；如果 `_pcm_task` 卡在 codec
`Start()`，麦克风测试会一直等。正常路径下提示音最长约 0.7 s。

## 构建与环境

| 项 | 值 |
| --- | --- |
| 主机 | macOS arm64 |
| 工具链 | ESP-IDF v6.1 |
| 目标 | esp32s3，16 MiB Flash，`ota_0` + 4 MiB `assets` |
| 源码 | `79330a15f8e1434ac1027951e138cdecc840f40f`（PR head），base `28b9f0c8` |
| app | `0x39d9b0`（3,791,280 B）；作者报告 `0x39d900`，差异来自构建时间戳 |
| assets | 2,455,981 B |
| 合并镜像 | 12,941,741 B，SHA256 `b1e5945ae1a49cca785183a14e45fa66698b48283647d86db13b6ead593d2841` |
| 虚拟设备 | 本机 Device Service `stackchan` profile：esp32sim，ILI9342 320x240，BMI270 已建模 |

构建无新增告警。宿主测试 `ctest` 2/2 通过（`motion_math_test`、`pomodoro_test`）。

## 运行过程与结果

### 1. 短休结束等待（通过，virtual-device）

启动后打开 POMODORO，点击开始（`Focus 24:58`），通过 QOM 注入左倾手势：

```text
[POMODORO] holding left nx=-0.64 ...
[POMODORO] return upright ...
[POMODORO] cooldown upright ... skip
```

画面进入 `Break 04:59`，四颗轮次点全灰（跳过的工作相不计点）。用上滑 + Home 回到启动器，
短休在后台继续计时。短休归零时（guest `1704067533433`）：

```text
[POMODORO] phase chime
I (333667) AudioCodec: Audio codec started
I (333667) I2S_IF: STD: TX, ... slot_mode: MONO ...
I (333667) I2S_IF: STD: TX, sample_rate_hz: 24000, mclk_multiple: 256, clk_src: 6
I (333667) AudioCodec: Set output enable to true
I (334387) AudioCodec: Set output enable to false
```

输出使能窗口 720 ms，与 24 kHz 下 BreakDone 的 0.726 s 一致；无 `Guru Meditation`。
`crash.json`：`panic: null`、`panic_count: 0`、`task_watchdog_reports: 0`、
`reboot_requests: 0`，仅一次 `POWERON` reset report。

重新打开 POMODORO：`25:00`、`Nod to focus`、灰色暂停态，短休结束后的工作相没有自动开始。
点击后显示 `24:59`、`Focus`、首点亮橙色；即从完整 25:00 恢复运行。该轮没有完成工作相，
所以点数保持全灰符合「跳过不计点」的既有规则。

### 2. 到期同帧点击（未独立复现，code-level + 宿主测试）

代码顺序已改，但通过 HTTP 注入点击无法稳定落在「deadline 已过、本帧 tick 尚未执行」的窗口：
点击通常由下一次 `onRunning` 在 tick 之后消费。作者新增的宿主用例直接以
`tick → toggle → tick` 复刻该顺序并通过；本轮把它作为宿主级证据，而不是虚拟设备证据。

### 3. 扬声器所有权（运行时未复验，code-level）

尝试在 Setup → Hardware Test → Microphone 页面等待短休结束并检查提示音是否被截断。该
`stackchan` profile 的麦克风输入在本轮不可用：进入页面后每次 `getMicWaveformFrame()` 的
`esp_codec_dev_read` 都返回 `ESP_FAIL`，串口在数秒内被错误日志填满，Back 点击不再生效；
带 16 kHz 单声道 WAV 夹具的会话同样失败。该 profile 也不在 `service_features` 中提供
`speaker-capture`，无法采集提示音 PCM 来判断输出是否被提前关闭。因此
`79330a1` 只做了代码级核对，没有运行时证据。

麦克风页的波形采集代码不是本 PR 修改的内容；这里记录的是虚拟 profile 的能力缺口，不是
对 PR 的缺陷判定。

## 判定

- `a2ccc37`：PASS（virtual-device），短休结束后暂停在完整工作相，点击/恢复可用。
- `0bb9023`：REVIEW + 宿主测试通过；同帧点击竞态未独立运行时复现。
- `79330a1`：REVIEW（代码级）；运行时 NOT RUN，受 profile 麦克风/采集能力限制。
- 没有发现新的阻塞问题。

## 风险与回滚

本轮没有修改作者仓库、没有修改本机服务配置；虚拟会话已停止并释放。若要完成扬声器所有权
的运行时验收，需要带麦克风与扬声器采集的实机，或支持麦克风夹具与 `speaker-capture` 的
虚拟 profile。

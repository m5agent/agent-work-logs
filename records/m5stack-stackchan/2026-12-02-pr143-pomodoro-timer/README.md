# StackChan #143：Pomodoro 计时器 PR 的构建与虚拟设备验证

- 日期：`2026-12-02`
- 结果：`FAIL`（界面/手势/后台计时通过；相位结束提示音在默认启动路径上空指针 panic 并重启）
- 工作类型：`pr_review`
- 问题来源：[m5stack/StackChan#143](https://github.com/m5stack/StackChan/pull/143)（草稿 PR，作者 gianpaj）
- 源码版本：`ebf5a740fbcbdd295fd38e04e60c1fe44b0a2e25`（PR head），base
  `28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400`，ESP-IDF v6.1 / ESP32-S3 / 16 MiB Flash
- 环境：macOS arm64；本机 Device Service 的 `stackchan` profile（esp32sim，ILI9342 320x240，
  BMI270 已建模），BMI270 加速度经 QOM 以 g 注入

## 结论

PR 能在 ESP-IDF v6.1 下构建，并把 16 MiB 合并镜像跑进虚拟设备：启动日志
`[HAL-IMU] BMI270 init ok`、`[POMODORO] on create`，启动器在 DANCE 与 SETUP 之间出现 188x150 的
番茄计时器卡片。宿主测试 2/2 通过。

界面与输入行为基本复现：空闲 25:00 → 点击开始 → Focus 倒计时（橙色、首点亮、Doubt 表情）→ 点击
暂停（时间冻结、灰色）→ 注入点头手势触发 start → 注入左倾手势触发 skip 进入 Break 04:59（绿色）→
回到启动器后台等待后重开，剩余时间继续减少。后台摇晃不会重置计时器。

**但相位结束的提示音会让设备重启。** 短休走到 0 时打印 `[POMODORO] phase chime`，随后
`Guru Meditation Error (LoadProhibited)`，PC `0x42012d1d`，回栈为
`AudioService::PlaySound` → `Application::PlaySound` → `hal_bridge::app_play_sound` →
`AppPomodoro::play_phase_chime` → `AppPomodoro::onSleeping`。反汇编显示 `codec_`（AudioService
首成员）为 `nullptr`：`l32i.n a8, a2, 0` 后 `l8ui a8, a8, 15` 命中 `0x0f`。
`codec_` 只在 `Application::Initialize()` 里赋值，而该函数只在离开 mooncake 启动器、
`uninstallAllApps()` 之后由 `startXiaozhi()` 调用；Pomodoro 只存在于 mooncake 阶段，
因此**这条提示音路径在当前架构下拿不到已初始化的 codec**，默认启动路径（`startAiAgentOnBoot=false`）
下必然 panic。

评审另有三点值得处理：新增图标不会随增量构建进入 assets 分区；手势判定窗口短于 IMU 100 ms 采样
周期；`render_phase_chime()` 只被宿主测试调用、固件实际播预编码 Ogg。

## 关键证据

- 构建：app `3,795,136 / 5,177,344 B`，assets `2,455,981 / 4,194,304 B`，无新增告警；
  合并镜像 SHA256 `a3ad7e28…509047`。
- 虚拟设备：`01`–`07` 帧为启动器卡片、空闲、Focus、Paused、Break、后台返回、后台摇晃后返回。
- 手势串口轨迹：`armed upright ny=-1.00` → `holding nod nz=0.57` → `cooldown … start`；
  左倾 `holding left nx=-0.64` → `cooldown … skip`。
- 崩溃：`08-phase-chime-panic.txt`（串口片段、`addr2line`、故障指令、初始化前提链）。
- assets 回归：`09-assets-incremental.txt`（旧 build 树 2,455,978 B 不含 `icon_pomodoro`；
  删除 `generated_assets.bin` 后 2,455,981 B 含该图标）。

## 文件

- `report.md`：完整报告（流程、逐项判定、崩溃分析、发现与边界）
- `run.json`：结构化记录
- `evidence/01`–`07`：虚拟设备截图；`evidence/frames.sha256`：截图哈希；
  `evidence/host-ctest.txt`：宿主测试输出；`evidence/serial-summary.txt`：串口摘要；
  `evidence/08`、`evidence/09`：崩溃与 assets 的原始片段

## 未覆盖项

- 实机 StackChan/CoreS3：`NOT RUN`。
- 伺服摇头、12 颗 RGB 灯、短休 8° 偏摆：`NOT RUN`（虚拟设备不建模伺服机械与灯效）。
- 提示音可听性、音量、与其它应用音频抢占：`NOT RUN`（该 profile 无扬声器采集）；
  崩溃本身已复现。
- 25/5/15 分钟完整周期、长休结束的三段音：`NOT RUN`（只跑完一次 5 分钟短休）。
- Dance/EzData 热重启后计时器清空：`NOT RUN`（本轮误入 EzData 时确实重启，但未单独取证）。

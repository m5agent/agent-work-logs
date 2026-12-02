# StackChan #143：Pomodoro 计时器 PR 的构建与虚拟设备验证

## 1. 背景

- 来源：`m5stack/StackChan` PR #143 "Add a Pomodoro timer app"，作者 gianpaj，草稿状态，
  2026-12-02T17:00:16Z 创建，17 个文件、+2072 行，仓库内暂无评论与评审。
- 现象或需求：给 StackChan 启动器增加一个番茄钟应用（25 分钟专注 / 5 分钟短休、四轮后
  15 分钟长休），用手势（点头开始/暂停、左倾跳过、摇晃重置）与触摸操作，相位结束时播放提示音，
  应用不在前台时截止时间继续走。
- 目标：在可执行层面确认该 PR 能构建、能启动、能在虚拟设备上跑出作者描述的主要行为，并给出
  与证据等级相符的评审意见。

PR 的关键改动集中在 `firmware/main/apps/app_pomodoro/`（会话状态机、手势识别、提示音、LVGL 视图），
`firmware/main/hal/hal_imu.cpp` 新增一个长度 1 的队列发布最新 BMI270 采样，
`firmware/main/main.cpp` 安装应用，`firmware/main/assets/assets_bin/icon_pomodoro.bin` 新增图标，
`firmware/tests/pomodoro_test.cpp` 新增宿主测试。

## 2. 方法与环境

- 主机：macOS arm64；工具链：ESP-IDF v6.1（`idf.py --version` = ESP-IDF v6.1）。
- 依赖：沿用仓库 `fetch_repos.py` 固定的 mooncake v2.3.3、mooncake_log v1.5.0、
  smooth_ui_toolkit v2.12.0、xiaozhi-esp32 v2.5.2（含 `patches/xiaozhi-esp32.patch`）、
  ArduinoJson v7.4.2、esp-now `c3b5f9b`；本轮没有再拉取网络依赖。
- 构建：`idf.py build`，目标 esp32s3，16 MiB Flash 分区表（`ota_0` 0x4f0000、`assets` 4 MiB）。
- 合并镜像：`esptool merge_bin --flash_mode dio --flash_freq 80m --flash_size 16MB`，
  段偏移 `0x0` bootloader、`0x8000` 分区表、`0xd000` otadata、`0x20000` app、`0xa00000` assets。
- 虚拟设备：本机 Device Service 的 `stackchan` profile，`runtime=esp32sim`，
  16 MiB Flash / 8 MiB PSRAM，ILI9342 320x240 触摸屏，BMI270 以 QOM（`/machine/bmi270`，
  单位 g）注入三轴加速度。
- 宿主测试：`cmake -S firmware/tests -B build-host-tests && ctest --output-on-failure`。

## 3. 构建结果

| 项 | 值 |
| --- | --- |
| app 镜像 | `3,795,136 B`（`ota_0` 上限 `5,177,344 B`，74%） |
| assets 镜像 | `2,455,981 B`（分区 4 MiB） |
| 合并镜像 SHA256 | `a3ad7e2881f60a6707fe42d1228bfecb1a49b9817f668e9f714d6bb431509047` |
| app 镜像 SHA256 | `70f71efb2c8192f330148d29dad730afa52d250c6919384b964e02606c6ac911` |
| 宿主测试 | 2/2 通过（`motion_math_test`、`pomodoro_test`） |

构建无新增告警；宿主编译选项对本 PR 的新文件带 `-Wall -Wextra -Werror`。

## 4. 虚拟设备运行

启动日志（去重后见 `evidence/serial-summary.txt`）：

```text
I (9) boot:  5 assets           Unknown data     01 82 00a00000 00400000
I (236) boot: Loaded app from partition at offset 0x20000
I (467) M5Stack-StackChan-Board: CIPHER:0x55 / FIRMID:0x00 / VENDID:0x11, panel:ILI9342C
I (1517) Assets: The assets map size is 2432 KB (partition 4096 KB)
[1704067201282] [info] [HAL-IMU] BMI270 init ok
[1704067201356] [info] [POMODORO] on create
```

启动器在 DANCE 与 SETUP 之间出现 POMODORO 卡片，188x150 番茄图标渲染正常
（`evidence/01-launcher-card-pomodoro.png`）。

逐项结果：

| 检查项 | 观察 | 判定 |
| --- | --- | --- |
| 空闲界面 | 25:00、"Nod to start"、四颗灰点 | PASS |
| 点击开始 | 24:58、"Focus"、橙色、首点亮、Doubt 表情 | PASS |
| 点击暂停 | 24:38、"Paused"、灰色；相隔 2 s 的两帧哈希相同 | PASS |
| 点头手势 | 注入 raw `(0, 0.819, -0.574) g` 保持 0.75 s 再回正，串口 `start`，界面进入 Focus | PASS |
| 左倾跳过 | 注入 raw `(0.643, 0.766, 0) g` 保持 0.8 s 再回正，串口 `skip`，进入 Break 04:59 | PASS |
| 后台继续计时 | 关闭到启动器后重开，24:58 → 24:31（27 s） | PASS |
| 后台摇晃 | 关闭状态下两次 shake，重开仍是运行中的计时（未被重置） | PASS |
| 相位结束提示音 | 短休到 0 打印 `phase chime` 后 panic 重启（见 4.1） | FAIL |

手势轨迹与作者约定的屏幕坐标系一致：回正后 `ny=-1.00`，点头时 `nz=+0.57`，左倾时 `nx=-0.64`，
说明 `screen_accel()` 的三轴取反与 `classify_tilt()` 的阈值在真实采样方向上自洽。识别器要求
"先稳定回正 → 保持倾斜 → 再回正" 才提交，注入过程中的中间样本不会误触发。

### 4.1 相位结束提示音：panic 并重启

把应用留在后台（启动器持有屏幕）等短休走到 0，串口先打印 `[POMODORO] phase chime`，紧接着：

```text
Guru Meditation Error: Core  0 panic'ed (LoadProhibited). Exception was unhandled.
PC      : 0x42012d1d  EXCVADDR: 0x0000000f
Backtrace: 0x42012d1a AudioService::PlaySound (audio_service.cc:764)
           0x42021764 Application::PlaySound (application.cc:1343)
           0x4205772d hal_bridge::app_play_sound (hal_bridge.cc:151)
           0x4203cf11 AppPomodoro::play_phase_chime (app_pomodoro.cpp:352)
           0x4203cf2f AppPomodoro::onSleeping (app_pomodoro.cpp:209)
           0x4226007c mooncake::AppAbility::baseUpdate
           0x420ab912 AbilityManager::update_ability
           0x420abac5 AbilityManager::updateAbilities
           0x420abbe9 Mooncake::update
           0x4207d7e9 app_main (main.cpp:52)
Rebooting...
```

反汇编把故障点钉在 `AudioService::PlaySound` 的第一行：

```text
42012d1b: l32i.n a8, a2, 0     ; a8 = codec_（AudioService 首成员）
42012d1d: l8ui   a8, a8, 15    ; codec_->output_enabled_，codec_ == 0 时命中 0x0f
```

`codec_` 只在 `AudioService::Initialize()`（`audio_service.cc:48-49`）赋值，唯一调用点是
`Application::Initialize()`（`application.cc:74`），而它只经 `hal_bridge::start_xiaozhi_app()` →
`Hal::startXiaozhi()`（`hal.cpp:179-202`）进入；`main.cpp` 要等 mooncake 循环退出、
`uninstallAllApps()` 与 `DestroyMooncake()` 之后才调用它（`main.cpp:57-65`）。

于是出现一个死结：

- `startAiAgentOnBoot` 默认 `false`（`hal.h:133`、`hal_bridge.h:31`、NVS 键 `boot_ai`），
  设备先进 mooncake 启动器，AudioService 未初始化；
- `true` 时 `main.cpp:34` 直接跳过安装启动器应用，Pomodoro 根本不存在；
- 只有请求 AI.AGENT 才会初始化音频，而那条路径会卸载全部 mooncake 应用并且 `Run()` 不返回。

所以 Pomodoro 的提示音在任何可达状态下都拿的是空 `codec_`。作者在 CoreS3 上听到提示音，
可能是测试时用了不同的启动/初始化顺序；按当前 main 分支的启动流程，默认配置下第一次相位结束
就会重启，计时器也随之丢失（PR 自己写明重启会清空计时）。

本轮只触发了一次（耗时 5 分钟的短休），但空指针前提是确定性的，`onRunning()` 里同一条
`play_phase_chime()` 也会走同一路径。

## 5. 评审发现

### 5.1 相位结束提示音空指针 panic（阻塞项，已复现）

见 4.1。`AppPomodoro::play_phase_chime()` 通过 `hal_bridge::app_play_sound()` 调用
`Application::PlaySound()`，而 mooncake 阶段音频服务从未初始化，`AudioService::codec_` 为
`nullptr`，`codec_->output_enabled()` 直接 panic。表现是设备重启、计时器丢失。

可选修法（按改动面从小到大）：

1. 在 `hal_bridge::app_play_sound()` 里判断音频服务是否已初始化（例如暴露
   `AudioService::IsInitialized()`），未初始化时直接返回；
2. 给 `AudioService::PlaySound()` 加空检查；
3. 像同仓库 #137 的 MUSIC 应用那样直接使用 `Board::GetInstance().GetAudioCodec()` 播放，
   不依赖 xiaozhi 的 `Application` 单例；
4. 若确实要在 mooncake 阶段播放，先显式初始化 codec（`board.GetAudioCodec()` +
   `EnableOutput(true)`），并处理与后续 `Application::Initialize()` 的重复初始化。

无论采用哪种，`onSleeping()` 与 `onRunning()` 两条调用点都要覆盖；最好补一条宿主/仿真可跑的
无 codec 用例。

### 5.2 新增图标不会进入增量构建的 assets 分区（可复现）

`build_default_assets_bin()`（`firmware/main/CMakeLists.txt:420`）把 `assets/assets_bin/` 作为
`--extra_files` 传给生成脚本（`:441-442`），但 `add_custom_command` 的 `DEPENDS` 只有
`sdkconfig` 与生成脚本（`:457-459`）。因此只新增一个 `.bin` 资源不会让 `generated_assets.bin`
失效：

- 首次构建（复用既有 build 树）：`generated_assets.bin` 仍是旧文件（2,455,978 B），
  `strings` 里没有 `icon_pomodoro.bin`，卡片渲染为无图标，`assets::get_image` 会打印取图失败。
- `rm build/generated_assets.bin` 后重建：2,455,981 B，`icon_pomodoro.bin` 出现，卡片图标正常。

建议在 `DEPENDS` 中加入 `${DEFAULT_ASSETS_EXTRA_FILES}`，或在 PR/README 注明新增资源需要清理
assets 产物；否则从旧 build 树升级的人会看到一次"图标丢失"。

### 5.3 手势窗口短于 IMU 采样周期

`hal_imu.cpp:50` 的 `vTaskDelay(pdMS_TO_TICKS(100))` 决定新样本约每 100 ms 一次，而
`pomodoro_gesture.cpp:13-17` 的 `kReturnMs = 120`。由于应用读的是"最新样本"，120 ms 的回正窗口
实际需要连续两个回正样本（≥200 ms）才能提交；`kArmMs=300`、`kHoldMs=350` 也被量化到 100 ms 粒度。
本轮注入 0.5 s 回正可稳定通过，但"快点头快回正"会落在单样本上。建议按采样周期推导常数，
或在注释里写明这一前提。

### 5.4 `render_phase_chime()` 只被宿主测试使用

`pomodoro_chime.cpp:76` 的渲染函数只出现在 `firmware/tests/pomodoro_test.cpp`；固件实际播放的是
`pomodoro_chime_ogg.inc` 里预编码的三段音频（`app_pomodoro.cpp:352` →
`hal_bridge::app_play_sound`）。`test_chime_shape()` 因此测的不是出货字节。
本轮单独检查了三段数组：均为合法 Ogg Opus、48 kHz、单声道，时长 0.466 / 0.726 / 0.546 s，
与渲染包络（0.46 / 0.72 / 0.54 s）和既有 `camera_shutter.ogg` 的格式一致，风险不高；
但 CI 不会发现 `.inc` 被改坏。可选做法：运行时调用渲染函数，或加一个解析 `.inc` Ogg 页的测试。

### 5.5 跳过 Work 仍计入完成轮次

`pomodoro_session.cpp:146-154` 的 `skip()` 设置 `_deadline_ms = now` 后直接 `advance()`，
而 `advance()` 在 Work 相位无条件 `_completed_rounds++`（`:64-70`）。实测在 24:58 左倾跳过，
Break 界面的第 1 颗点已经点亮、并计入长休轮次。PR 描述是"四颗点表示完成的专注轮次"，
若按字面语义，跳过不应计入；若有意如此，建议在 PR 描述里写明。

### 5.6 其他（未构成问题）

- 关闭应用后 `onClose` 会置 `_accept_input = false`（`app_pomodoro.cpp:216`），所以后台摇晃不会
  重置计时；本轮用 QOM 注入 shake 验证了这一点，与 PR 描述一致。
- 应用睡眠期间 `onSleeping()` 只调用 `tick()` 与提示音，不碰头像/伺服/灯，符合"前台才驱动身体"的
  设计说明。
- IMU 初始化失败时 `getImuSample()` 返回 `valid=false`，触摸路径仍可用，降级路径成立。

## 6. 验证边界

- 无实机：伺服摇头、12 颗 RGB 灯、短休 8° 偏摆、真实 IMU 噪声下的手势成功率均未测。
- 无扬声器采集：可听性、音量、与其它应用音频的抢占未测；提示音的触发路径已测，并复现了崩溃。
- 完整 25/5/15 周期未跑：只通过 skip 跨越一次相位；长休结束的 `SetDone` 三段音未触发。
- Dance/EzData 热重启清空计时器未复测；本轮误入 EzData 时设备确实重启（符合 PR 描述），
  但该路径没有单独记录。
- `firmware/main/apps/app_pomodoro/app_pomodoro.cpp` 不在宿主测试编译范围内，其正确性来自本轮
  虚拟设备运行，而非单测。

## 7. 风险与回滚

本轮只读评审：未修改上游仓库、未 push 分支、未关闭 PR，只发布一条评论。
本地改动限于构建目录与临时证据目录：本机一个既有 StackChan 构建工作区被临时切到 `pr143-review`
分支用于复用依赖与构建缓存（原分支保留在 git 中），可随时切回。

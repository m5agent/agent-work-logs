# 报告：M5Unified #454 `M5.Buzzer` 评审

## 1. 目标与范围

评审 [m5stack/M5Unified#454](https://github.com/m5stack/M5Unified/pull/454) 的当前 head
`9ad1c39369964e8d723c535ae0fc77712e01401a`。PR 新增 `M5.Buzzer`，提供单音
`tone(frequency, duration)`、`stop()`、`isPlaying()`、`isEnabled()`；两个输出后端：

- 内部扬声器/蜂鸣器：在 `Speaker_Class` 的 8 个公共通道之外增加第 9 个 mixer 通道，
  由 Buzzer 独占；
- CoreMatrix（ESP32-C61）：M5IOE1 的 PWM 通道 3（IO11）驱动，G2 供电，`M5.update()`
  负责有限音的停止与重试。

本次只做只读评审：没有修改 M5Unified/M5GFX，没有 push 上游，没有关闭条目。

## 2. 改动面与代码走查

改动 9 文件 +471/−40：

| 文件 | 内容 |
| --- | --- |
| `src/utility/Buzzer_Class.hpp` / `.inl` | 新类；Speaker 后端查表选点、PWM 后端互斥/截止时间/重试；C61-only 代码 |
| `src/utility/Speaker_Class.hpp` / `.inl` | 第 9 通道、公共通道掩码、`_queue_raw()` 通道参数、`_play_buzzer()`、buffer release 回调仅公共通道 |
| `src/M5Unified.hpp` / `.cpp` | `Buzzer` 成员、`_io_expander` 前移保证析构顺序、包含新 `.inl` |
| `src/M5Unified.inl` | 内部扬声器选择标记、C61 `_attachIOE1()`、`M5.update()` 调用 `Buzzer.update()` |
| `src/utility/Power_Class.inl` | `_powerOff()`、`deepSleep()`、`lightSleep()` 的 `SleepGuard` |
| `examples/Basic/Buzzer/Buzzer.ino` | 新示例 |

### 2.1 公共通道隔离

`Speaker_Class.hpp:347-349` 把 `buzzer_channel = sound_channel_max`（8）、
`sound_channel_count = 9`、`public_channel_mask = 0xFF` 定义为私有常量；
`_play_channel_bits` 原本就是 `std::atomic<uint16_t>`，第 9 位可容纳。
`isPlaying()`、`getPlayingChannels()`、`stop()` 全部用公共掩码过滤；
`_end_locked()` 与 mixer 循环用 `sound_channel_count` 覆盖第 9 路；
`_set_next_wav_locked()` 的 `chmask` 从 `uint8_t` 改为 `uint16_t`；
`_cb_buffer_release` 在 `ch < sound_channel_max` 时才调用
（`Speaker_Class.inl:794, 820`），因此 Buzzer 的静态方波表不会被当作可释放 buffer。

外部 `playRaw()` 的越界通道仍映射到“自动选公共通道”的 sentinel
（`Speaker_Class.inl:1381-1387`），不会误占第 9 路。`stop(uint8_t)` 对 `>= 8`
的通道仍走“停止全部公共通道”，与新文档一致。

### 2.2 Speaker 后端选点

`Buzzer_Class.inl:50-85`：

- `duration == 0`、非有限频率、`f < 1` 直接拒绝；
- 有限时长用 `round(f * duration / 1000)` 得到整周期数，最小 1；
- 方波表固定 32 点，按 `f * points > sample_rate` 从 32→16→8→4 缩小，
  取居中的低/高各半段；
- `_play_buzzer()` 以 8-bit unsigned、单声道、`stop_current=true` 入队。

`Speaker_Class.inl:1416` 的 `rate_ok` 对 Buzzer 通道要求
`2 * sample_rate_period < _cfg.sample_rate * points`，等价于 `f < sample_rate/2`；
这就是头文件“Speaker: below half the sample rate”的实际边界。

### 2.3 内部扬声器选择（最新提交的行为等价改写）

旧 head 用 `internal_speaker_selected` 正向标记；新 head 改成
`external_speaker_selected`，最终条件为
`cfg.internal_spk && !external_speaker_selected`（`M5Unified.inl:2823-2826`）。
本次逐条核对了所有 `spk_cfg.pin_data_out` 赋值：

- AtomS3 的 Atomic SPK / Atomic Echo（2444、2452）、StickC 的 HAT SPK2 / HAT SPK
  （2653、2669）、Atomic Echo（2734、2745）、Module Display / RCA（2798）都设置了
  `external_speaker_selected = true`；
- 其余内部扬声器分支都在 `cfg.internal_spk` 内设置 `pin_data_out`，没有外部覆盖标记。

因此当前板卡矩阵下两种写法的结果一致；代价是未来若新增一个只设置 `pin_data_out`
而不打任一标记的分支，Buzzer 会默认认为它是内部输出。这是可维护性提示，不是当前缺陷。

### 2.4 CoreMatrix（ESP32-C61）

- `_setup_i2c()` 的 `board_M5CoreMatrix` 分支创建 M5IOE1 后调用
  `Buzzer._attachIOE1(*ioexp)`（`M5Unified.inl:1704-1710`），先清 PWM ch3、再拉低 G2；
- PWM 通道枚举为 `pwm_ch3 = 2 // IO_11`（`M5IOE1_Class.hpp:38`），与 PR 描述一致；
- `tone()` 把频率四舍五入到 1..65535，调用 `setPwmFrequency()`（IOE1 所有通道共享），
  再置 50% duty（2048/4095）；有限音记录 `esp_timer_get_time()` 截止时间；
- `M5Unified::update()` 在 `CONFIG_IDF_TARGET_ESP32C61` 下调用 `Buzzer.update()`，
  在同一把 `_ioe1_mutex` 下停止，失败则每 20 ms 重试，3 次后切 G2；
- `Power_Class::_powerOff()`、`deepSleep()`、`lightSleep()` 用 `SleepGuard` 在入口
  停音并掉电，睡眠被取消也不恢复；
- 析构顺序：`_io_expander` 前移到类首（`M5Unified.hpp:85-86`），`Buzzer` 声明在
  `Speaker` 之后、`_io_expander` 之后，因此 Buzzer 先析构、IOE 仍在。

未发现与 PR 描述矛盾的地方。代码层面唯一的粗粒度限制是 IOE1 的 PWM 频率全局共享，
以及所有 Buzzer/`M5.update()` 调用都可能触碰内部 I2C；PR 描述已写明，最新头文件
注释被压缩后仍需保留这些操作性提示（见第 6 节）。

## 3. 构建与虚拟设备

- 工具链：`arduino-cli 1.6.0`、`esp32:esp32@3.3.13`；
  FQBN `esp32:esp32:esp32s3:FlashSize=8M,PartitionScheme=huge_app,CDCOnBoot=default`；
- M5Unified PR head `9ad1c39`、M5GFX `603092a`（0.3.0）；
- Cardputer-ADV 合并镜像 8 MB，导入本机 review Device Service 的 `cardputer-adv`
  profile（QEMU ESP32-S3，`m5cardputeradv`，board 24，ESP32-S3FN8，无 PSRAM）；
- 串口：`BUZZER board=24 enabled=1`，ROM banner `ESP-ROM:esp32s3-20210327`，
  `POWERON`；
- 采集：`GET /api/v1/sessions/{id}/audio.pcm` 的 native I2S 窗口，mono s16le 48 kHz。

三个探针：

1. `code/Buzzer.ino`：参数拒绝、连续音、有限 150 ms 音、公共通道隔离、
   `Speaker.stop()` / `Speaker.end()`、最终 2 s 2 kHz 音；
2. `code/Buzzer2.ino`：先做有限 150 ms 音、再做热管线 `stop()`，单独测冷/热耗时；
3. `code/Buzzer4.ino`：公共通道 2400 Hz（2000 样本、100 个整周期）单独播放 →
   Buzzer 2000 Hz 加入 → Buzzer 停止，验证真实混音。

构建产物与 hash 见 `evidence/build.txt`。

## 4. 结果

### 4.1 API 契约（`evidence/serial-full.txt`）

`fail=2`，两项都是墙钟耗时断言：

- `continuous_stopped FAIL`：首音后 50 ms 内 `isPlaying()` 仍为 true；
- `finite_timing FAIL`：150 ms 音的 `isPlaying()` 在 1000 ms 超时后仍为 true
  （打印 `finite_elapsed_ms=1006`）。

其余全部 PASS：参数拒绝、连续音启动、公共通道计数 0、公共通道与 Buzzer 并存时
`getPlayingChannels()==1`、公共通道在 Buzzer 结束后仍播放、`Speaker.stop()` 保留
Buzzer、`Speaker.end()` 停止 Buzzer、`Buzzer.stop()` 清零。

### 4.2 冷/热计时（`evidence/serial-timing.txt`）

- 单独先做 `tone(1000,150)`：20 ms 时 `isPlaying()==1`；`idle_after_ms=1134`；
- 500 ms 后 `tone(2000)` 连续音、100 ms 后 `stop()`：`stop_idle_after_ms=16`；
- `fail=0`。

解释：该虚拟设备第一次启动 Speaker/I2S 的冷启动约 1 s，首音的真实音频只有
150 ms（PCM 见下），`isPlaying()` 的异步清理被冷启动拖长。头文件本来就写明
Speaker 后端“can stay true briefly after stop()”，因此这是虚拟设备限制，不是
PR 的行为缺陷；真实硬件上的时间由作者的实机结果覆盖。

### 4.3 PCM 频率、时长与混音（`evidence/pcm-analysis.txt`）

方法是 s16le mono 48 kHz 的符号 run-length（稳定半周期）和单频 DFT：

- `tone(1000,150)`：299 个 24-sample 半周期 = 7176 samples = **149.5 ms**，
  频率 **1000 Hz**；
- `tone(2000)`：12-sample 半周期 = **2000 Hz**；
- 公共通道 2400 Hz 单独：DFT 2400 Hz = **1903**，2000 Hz = 0；
- 公共通道 + Buzzer 2000 Hz：2000 Hz = **5130**，2400 Hz = **1903**，两路同时存在；
- `Buzzer.stop()` 后：2000 Hz = 0，2400 Hz = **1903**，公共通道继续。

这证明第九路 mixer 确实与公共通道混合，且停止 Buzzer 不会影响公共通道。首次用
64-sample 公共 buffer 的探针在重采样回绕处产生了 11/13-sample 的杂散，已弃用；
`Buzzer4` 使用 2000-sample 整周期 buffer 后结果干净。

### 4.4 C61 本机构建

见 `evidence/c61-build.txt`。本机目录没有 CoreMatrix/C61 虚拟设备 profile，PWM 的
运行时时序、G2 掉电和睡眠行为均为 `NOT RUN`；C61 分支只有本机构建（以及 fork 的
ESP-IDF 6.1 CI）覆盖编译。

## 5. 未覆盖与风险

- 未在真实硬件上听音、测响度/失真/功放增益/电气波形；作者在 Basic、StickCPlus2、
  CoreS3 SE、CoreMatrix 上的结果未复现；
- 未运行 CoreMatrix PWM（无 profile），无法验证 G2 上电/掉电、睡眠取消、I2C 重试；
- 未逐板运行 40+ 个 `internal_spk` 分支，只做了源码核对；
- 未测 PC/SDL、长稳、并发 `tone()`/`stop()`、音量与主音量；
- 未验证 Arduino-ESP32 的 C61 构建（3.3.13 无 C61 board）；
- `isPlaying()` 的墙钟延迟在真实硬件上可能远小于虚拟设备，需以硬件为准。

## 6. 评审意见（非阻塞）

1. **CI 覆盖**：`ArduinoBuild.yml` 只编译
   `examples/Test/build_test/build_test.ino`，而 `main.cpp` 的 `test_speaker()`
   （`examples/Test/build_test/main/main.cpp:20`）没有 Buzzer 调用；
   `examples/Basic/Buzzer/Buzzer.ino` 也不在 CI 编译范围。建议加一个
   `test_buzzer()`，让每个矩阵条目（含 C61）都编译到新 API 的调用点，而不只是
   库自身的 translation unit。
2. **README**：新示例没有出现在 README 的 Basic 示例列表
   （`README.md:30` 附近）。
3. **头文件注释**：最新提交压缩注释后，删掉了几个对使用者有实际影响的说明：
   麦克风/扬声器共享资源时要先停止录音；CoreMatrix 上 `M5.update()`/`stop()`
   也会访问共享 I2C，不只是 `tone()`；sleep/power-off 停止后不恢复。建议至少恢复
   这几句的简短版本，否则用户只读头文件时容易踩坑。
4. **注释准确性（可选）**：`Buzzer_Class.inl:82` 的
   “Keep the input rate within the output rate” 在 4 点表底线不成立
   （48 kHz、15 kHz → 60 kHz 输入，仍被接受）；可改成“尽量不超过”，或把上限
   收到 `sample_rate/4`。

## 7. 回滚与影响

本次没有修改上游代码，也没有修改本机服务；虚拟设备 session 均已停止并释放。
评审结论不改变 PR 的合并状态，是否合并由维护者决定。

## 8. 追加复核：`ff36680`（作者 09:10Z 更新后）

作者在 2026-11-27T09:10Z 回复，采纳 1-4 点，并把 Buzzer 的 Speaker 输出改为
“`M5.begin()` 配置的任何 Speaker 输出，包括 HAT / ATOMIC / Module Display / RCA”，
删除了 `external_speaker_selected` 标记。随后 head 被 force-push 到
`ff36680957c0a4cac5614ba07e326870617f6905`（原 `9ad1c39`）。

### 8.1 采纳项核对（源码 + CI）

- `examples/Test/build_test/main/main.cpp` 新增 `test_buzzer()` 并在 `setup()` 调用；
  ArduinoBuild 编译 `build_test.ino`，IDFBuild 在 `examples/Test/build_test` 执行
  `idf.py build`；作者 fork 在 `ff36680` 的 Arduino Build / ESP-IDF Build（含
  `esp32c61 (IDF 6.1)`）/ SourceCheck 均 success。
- README 已加入 Buzzer 示例条目；头文件恢复了 mic/speaker 共享、睡眠/关机不恢复、
  I2C 覆盖 `tone()`/`stop()`/`M5.update()`、I2C 失败可能改变当前音的说明；
  4 点表下限的注释已改写。

### 8.2 隔离与 PCM（cardputer-adv，虚拟设备）

26/26 检查 PASS：参数拒绝不扰动状态、Buzzer 不计入 `Speaker.isPlaying()`/
`getPlayingChannels()`、公共通道在 Buzzer 起停期间保持、`Speaker.stop()` 不影响
Buzzer、`Speaker.end()` 停止 Buzzer。

PCM（mono s16le，帧均 Hann 幅度）：公共 1378 Hz 单独 948/31；Buzzer+公共
945/2564；`Buzzer.stop()` 后 946/0（1378/2000 Hz）。即两路确实混合，停一路不影响另一路。

### 8.3 时序疑点关闭

同 probe 对照：公共 `Speaker.tone(1000,150)` 暖启动 652 ms（首次 1181 ms），
`Buzzer.tone(1000,150)` 697 ms，而 guest 时钟为实时（guest 4465 ms vs host 4445 ms）。
虚拟 I2S 每秒仅消费约 11.0k 采样（标称 48k），150 ms 音频 → 657 ms（实测 656 ms），
100 ms → 438 ms（实测 433 ms）。原 PARTIAL 时序疑点归因为虚拟设备节奏，不是
`isPlaying()` 延迟缺陷；未在硬件复现。

### 8.4 外部输出改动 A/B（core2，虚拟设备）

`internal_spk=false` + `external_speaker.module_rca=true`，同一 sketch：

| head | isEnabled | tone(1000,150) | 连续音 + stop |
| --- | --- | --- | --- |
| `9ad1c39` | 0 | 拒绝 | 拒绝 |
| `ff36680` | 1 | 启动并到 idle | 100 ms 在播，stop 后 10 ms 到 idle |

说明外部配置现在确实挂上了 Speaker；`isEnabled()` 读 `pin_data_out`。外部输出的
声音内容未验证（Device Service 仅对 Cardputer 有 PCM 采集）。

### 8.5 仍未覆盖 / 后续动作

- 任何一种外部输出（HAT SPK / Atomic SPK / Module Display-RCA）的硬件冒烟未做，
  已请作者补测；Basic(DAC)+CoreMatrix 的重跑不经过本次改动的 `_speaker` 挂接分支。
- CoreMatrix/C61 运行时仍无 profile；CoreMatrix 上 PWM 优先于外部 Speaker，
  “any output” 在该板上不成立，已在评论中作为文档建议提出。
- `test_buzzer()` 的 `while (isPlaying())` 无超时，C61 上双重 I2C 失败会使
  `_ioe1_playing` 保持 true，示例会自旋；已作为非阻塞建议提出。
- 评论：https://github.com/m5stack/M5Unified/pull/454#issuecomment-7214690138

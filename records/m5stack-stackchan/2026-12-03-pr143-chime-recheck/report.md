# StackChan #143 Pomodoro 提示音修复复验报告

## 背景

2026-12-02 的评审在 `ebf5a74` 上复现了 PR #143 的相位结束提示音崩溃：短休走到 0 时
`[POMODORO] phase chime` 之后 `Guru Meditation Error (LoadProhibited)`，回栈为
`AudioService::PlaySound → Application::PlaySound → hal_bridge::app_play_sound →
AppPomodoro::play_phase_chime → AppPomodoro::onSleeping`。原因是 mooncake 应用阶段
`AudioService::codec_` 尚未由 `Application::Initialize()` 赋值，默认启动路径下必然空指针。

作者随后回复并推送了三个提交：

- `e8abcc4`：提示音不再经 `Application`/`AudioService`，改为 `render_phase_chime()` 在
  codec 输出率现场生成 PCM，由新增的 `Hal::playPcm()` 写 `Board::GetInstance().GetAudioCodec()`；
- `d25af41`：`assets.bin` 自定义命令增加 `CONFIGURE_DEPENDS` glob 依赖；
- `5fe6777`：跳过工作相不再计完成轮次。

本轮只做只读复验，不回改作者仓库，不关闭 PR。

## 环境与构建

| 项 | 值 |
| --- | --- |
| 主机 | macOS arm64 |
| 工具链 | ESP-IDF v6.1 |
| 目标 | esp32s3，16 MiB Flash，`ota_0` + 4 MiB `assets` 分区 |
| 源码 | `5fe6777df33ce93b10711646e7b5f7b53df83da5`（PR head），base `28b9f0c8` |
| 合并镜像 | 12,941,741 B，SHA256 `c4808f90caee14b3a8136bce99211c3ea8f3d925fa7de01cee4dad90c5b75b15` |
| 固件 ID | `908c100c3f97f504dc7daf94c6ca26f6508e4e75694e93c1486536485dfbd441` |
| 虚拟设备 | 本机 Device Service `stackchan` profile：esp32sim，ESP32-S3，ILI9342 320x240，BMI270 已建模 |
| 会话 | `51c47a285b364d0e999b2ee609ef1b79` |

构建结果：app `3,791,120 B`（`0x39d910`，与作者报告的 `0x39d900` 基本一致，差异来自构建时间戳），
assets `2,455,981 B`，无新增告警。宿主测试 `ctest` 2/2 通过（`motion_math_test`、
`pomodoro_test`）。

镜像由 bootloader、partition-table、ota_data_initial、app、generated_assets.bin 在
`0x0 / 0x8000 / 0xd000 / 0x20000 / 0xa00000` 合并，经 `POST /api/v1/artifacts` 上传、
`POST /api/v1/firmware/import` 绑定 `stackchan` 后创建会话。

## 复验过程与结果

### 1. 启动与卡片

串口出现 `[Launcher] on create`、`[POMODORO] on create`；启动器在 DANCE 之后出现
`POMODORO` 卡片，图标为番茄计时器，尺寸与相邻卡片一致（`08-pomodoro-card.png`）。
在已有 build 目录 `touch icon_pomodoro.bin` 后 `idf.py build`，`build_default_assets.py`
重新执行并输出 `Processed 19 extra files`、`Successfully generated assets.bin`，
`generated_assets.bin` 时间戳从 `03:45:57` 更新到 `03:54:32`，无需删除旧产物。上一轮的
「图标不随增量构建进入 assets」问题已解决。

### 2. 跳过工作相不计轮次

注入直立姿态后点击开始：`Focus 24:58`，此时第一颗点是「当前轮次」高亮（代码
`refresh_view()` 中 `current = phase == Work && i == completed_rounds`），不代表已完成。
左倾回正触发 `skip` 后进入 `Break 04:59`，四颗点全部灰色，说明跳过的工作相没有计为完成轮次。
宿主测试 `test_fourth_round_is_the_long_break()` 另外覆盖了「跳过第四轮工作相不进入长休」的
组合。

### 3. 后台提示音（原复现路径）

短休开始于 guest `65.7 s`，随后用上滑手势呼出 Home 按钮并点击，`[POMODORO] on close`
回到启动器。短休剩余时间在启动器阶段继续减少。guest `366.0 s` 相位归零：

```text
I (365967) CoreS3AudioCodec: Duplex channels created
I (365977) ES7210: Enable ES7210_INPUT_MIC1..3
I (365987) CoreS3AudioCodec: CoreS3AudioCodec initialized
[1704067566003] [info] [POMODORO] phase chime
I (366237) AudioCodec: Audio codec started
I (366237) I2S_IF: STD: TX, data_bit: 32, slot_bit: 32, ws_width: 32,
            slot_mode: MONO, slot_mask: 0x1
I (366237) I2S_IF: STD: TX, sample_rate_hz: 24000, mclk_multiple: 256, clk_src: 6
I (366237) AudioCodec: Set output enable to true
I (366957) AudioCodec: Set output enable to false
I (370187) SystemInfo: free sram: 88571 minimal sram: 39828
I (380187) SystemInfo: free sram: 88571 minimal sram: 39828
...
```

关键点：

- 没有 `Guru Meditation`，没有 `speaker busy, pcm dropped`；
- 输出使能窗口 720 ms，与 `render_phase_chime(BreakDone)` 在 24 kHz 下的 0.726 s 一致，
  说明整段 PCM 被写入 codec；
- 串口从 370 s 持续到 450 s 以上，会话保持 `running`，没有重启；
- 归零后应用处于关闭状态，重新打开显示下一工作相 `23:18`，说明跨相位计时正常。

`e8abcc4` 的路径与旧路径的差异在串口上也可见：旧版本调用
`hal_bridge::app_play_sound` 时根本没有 `AudioCodec: Audio codec started`，因为
`AudioService::Initialize()` 从未执行；新版本由 `Hal::playPcm()` 的任务直接调用
`codec->Start()`，所以第一次提示音时才出现 codec/I2S 初始化。

### 4. 前台提示音

在下一工作相重新打开应用，左倾跳过进入第二个短休 `04:59`，保持应用在前台等待归零。
guest `783.0 s` 同样出现 `phase chime`、I2S TX 24000 Hz 单声道、输出使能
`783.227 s → 783.937 s`（710 ms）后关闭，无 panic，随后进入下一工作相（`22:50`）。
两个调用点（`onRunning` / `onSleeping`）都走 `play_phase_chime()`，本轮两条路径各覆盖一次。

第二次播放时串口多了一条非致命错误：

```text
I (783217) AudioCodec: Audio codec started
E (783217) i2s_common: i2s_channel_disable(1516): the channel has not been enabled yet
```

它来自 `CoreS3AudioCodec::EnableOutput()` 每次重新 `esp_codec_dev_open()` 时对尚未使能的
I2S 通道执行 disable；本轮第二次及以后的提示音都会打印一次，但随后
`Set output enable to true/false` 与 710 ms 输出都正常，未影响播放，也未导致重启。
如果作者希望日志干净，可在重复 `Start()` 前先判断 codec 已启动，或在 `EnableOutput()`
里跳过未使能通道的 disable；不影响本 PR 的修复结论。

### 5. Ogg 与采样率

`pomodoro_chime_ogg.inc` 已删除，仓库内无 `phase_chime_ogg` 引用。
`play_phase_chime()` 先以 `render_phase_chime(chime, nullptr, 0, rate)` 取长度，再按
`GetHAL().getSpeakerSampleRate()` 生成 PCM；StackChan 的 `AUDIO_OUTPUT_SAMPLE_RATE` 为
24000，`getSpeakerSampleRate()` 返回 codec 的 `output_sample_rate()`，与串口 I2S 的
24000 Hz 一致。宿主测试验证三种提示音的形状与长度，设备侧播放的是同一份渲染结果。

### 6. 手势窗口

`kArmMs=300`、`kHoldMs=350`、`kReturnMs=120`，IMU 每 ~100 ms 采样一次。作者所说的
「nod hold 实际约 400 ms」与 350 ms 上取整到 5 个采样一致；回正需要第二个采样，约多
100 ms。本轮 0.7 s 左倾和 1.0 s 保持都能触发，未发现功能性问题，属于设计取舍。

## 判定

| 检查 | 结果 |
| --- | --- |
| 构建 + 宿主测试 | PASS |
| 启动器卡片与图标 | PASS |
| 跳过工作相不计点 | PASS |
| 后台短休结束提示音（原崩溃路径） | PASS：720 ms codec 输出，无 panic，会话继续 |
| 前台短休结束提示音 | PASS：同样无 panic |
| assets 增量重建 | PASS：touch 后自动重生成 |
| Ogg 删除 / 24 kHz 渲染 | PASS（代码 + 串口采样率一致） |
| 声学可听性 / 音量 | NOT RUN：profile 无扬声器 PCM 采集 |
| 实机 StackChan/CoreS3 | NOT RUN：本轮无实机 |
| 完整 25/5/15 周期、长休三段音 | NOT RUN：长休门控仅宿主测试 |

## 证据等级与边界

- 证据等级：`virtual-device validation`（运行态）+ `build`（增量构建与宿主测试）。
  不是 `hardware validation`。
- 虚拟设备只证明 PCM 按 24 kHz 写入 codec、输出使能时长与渲染长度一致；不证明扬声器实际
  发声、音量、音色或与 AI 语音服务共用 codec 时的电平。
- 作者「CoreS3 实机同样有此 bug」的说法未在本机核实，仅作为作者陈述引用。
- 伺服、RGB 灯、短休 8° 偏摆、Dance/EzData 重启后的计时器状态均未复测。

## 复现命令（节选）

```bash
# 构建
cd firmware && python3 ./fetch_repos.py
source "$IDF_PATH/export.sh" && idf.py build

# 合并 16 MiB 镜像
python -m esptool --chip esp32s3 merge_bin -o merged.bin \
  --flash_mode dio --flash_freq 80m --flash_size 16MB \
  0x0 build/bootloader/bootloader.bin \
  0x8000 build/partition_table/partition-table.bin \
  0xd000 build/ota_data_initial.bin \
  0x20000 build/stack-chan.bin \
  0xa00000 build/generated_assets.bin

# 上传 + 导入
curl -X POST -H 'Content-Type: application/octet-stream' \
  --data-binary @merged.bin $DEVICE_SERVICE/api/v1/artifacts
curl -X POST -H 'Content-Type: application/json' \
  -d '{"device_id":"stackchan","artifact_id":"<sha256>"}' \
  $DEVICE_SERVICE/api/v1/firmware/import

# 会话（esp32sim）
curl -X POST -H 'Content-Type: application/json' \
  -d '{"device_id":"stackchan","firmware_id":"<id>","ttl_seconds":3600}' \
  $DEVICE_SERVICE/api/v1/sessions

# BMI270 左倾注入 -> skip
curl -X POST -H 'Content-Type: application/json' \
  -d '{"path":"/machine/bmi270","property":"accel-x","value":0.643}' \
  $DEVICE_SERVICE/api/v1/sessions/<id>/qom
```

## 风险与回滚

- 本轮没有修改作者仓库，也没有修改本机服务配置；虚拟会话在采集证据后停止并释放。
- 若后续要在实机验收，需单独安排 CoreS3/StackChan 并采集扬声器输出；虚拟结果不能替代。

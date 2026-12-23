# StackChan PR #149 完整复核报告

## 1. 目标与上下文

- PR：https://github.com/m5stack/StackChan/pull/149
- 标题：Add opt-in on-device music-reactive dance
- 作者：buttaRahul（外部 fork，跨仓库 PR）
- 状态：OPEN，0 评论、0 review、无 m5agent 历史回复；GitHub API `mergeable=false`,
  `mergeable_state=dirty`
- head：`3f4a975ea2fd950a664cb9407dcf68567bcade0a`，父提交 `28b9f0c8`
  （main 已到 `1f49cfe8`）
- 改动：23 个文件，+8174 / -1；新增 `firmware/main/stackchan/song/`、训练工具、
  Kconfig/CMake/idf_component.yml、HAL 接入与 xiaozhi patch 的 mic tap。

PR 声称：默认关闭且关闭时完全编译掉、不链接 esp-tflite-micro；开启后在 CoreS3 上检测音乐
并跳舞，语音/安静环境不误触发；对话时暂停检测；boot self-test 验证特征逐位一致；新增约
30 KB flash。

## 2. 复核方法

1. 拉取 PR head 与当前 main；用 `git merge-tree` 检查合并冲突；对比 PR 内层 patch 与 main
   的 xiaozhi patch。
2. 用 ESP-IDF v6.1 在相同依赖（xiaozhi v2.5.2、StackChan repos.json 组件）下构建
   feature-off（默认）与 feature-on（`CONFIG_STACKCHAN_SONG_DETECTOR=y`,
   `CONFIG_STACKCHAN_SONG_MIN_RMS=800`, `RECORD` 关闭）两套镜像；比较 app 大小与 ELF 符号。
3. Host 编译 `song_features.cpp`，直接对 `song_test_vectors.h` 的 3 组 PCM/预期 int8
   特征图做逐值比较。
4. 上传合并镜像到本机 Device Service `stackchan` profile，分别创建 on/off 会话，采集
   串口与截帧；观察 SongDet 自检、任务启动、系统状态；会话结束后删除（`purge=0`）。
5. 静态核对触发阈值、modifier id 生命周期、依赖声明与文档数值。

## 3. 发现

### 3.1 合并冲突

PR 分支父提交 `28b9f0c`，当前 main `1f49cfe` 已合入 #145 与 #140，均修改
`firmware/patches/xiaozhi-esp32.patch`。`git merge-tree --write-tree main HEAD` 报该文件
内容冲突。把 PR 新增的 `main/audio/audio_service.cc` 两段 hunk 单独提取并应用到
“v2.5.2 + 当前 main patch” 的树，`git apply --check` 通过，说明冲突主要是合并补丁文本的
hunk 上下文，rebase 后重生成 patch 即可，但仍需在更新后的音频路径上重跑验证。

### 3.2 对话暂停未实现

- `firmware/main/stackchan/song/song_detector.h:30` 声明 `void SetActive(bool active);`
- `song_detector.cpp:86` 定义 `static std::atomic<bool> s_active{true};`，
  `:219` 读取它决定是否跳过检测
- 启用分支没有 `SetActive` 定义；全仓只在禁用分支的 no-op stub（`:41`）出现
- PR patch 只在 `AudioInputTask` 加了 `song::Feed(...)`，没有在对话状态调用 `SetActive(false)`
- 因此 PR 描述中的 “pauses while a voice conversation is active” 不成立；若外部调用还会
  链接失败。

### 3.3 Flash 成本

- feature-off app：`3,779,168 B`
- feature-on app：`4,082,464 B`
- 增量：`303,296 B`（296.2 KiB）
- ELF 内功能静态数据合计 `161,960 B`：
  - `g_song_model` `26,312 B`
  - `g_song_melfb` `32,896 B`
  - `g_song_hann` `2,048 B`
  - `g_song_tv_pcm_0/1/2` `96,000 B`
  - `g_song_tv_feat_0/1/2` `4,704 B`
- 其余约 `141 KB` 为链接进来的 TFLite-Micro/kernels/feature 代码。
- `README.md:7` 与 `Kconfig.projbuild:1040` 写 `~30 KB`，与实际相差约 10 倍。
- 测试向量被 `Start()->RunSelfTest()` 引用，不会被 `--gc-sections` 丢弃；若要压缩 flash，
  应将自检向量改为 host 测试或缩减为一个短向量。

### 3.4 依赖声明与关闭态

- `idf_component.yml:131`：`espressif/esp-tflite-micro: "*"`，未固定版本。
- PR 未更新 `firmware/dependencies.lock`；本地 configure 自动加入 `esp-tflite-micro`
  1.4.4 并增加 25 行 lock。
- feature-off 时 ELF 中 0 个 tflite 符号、SongDet 目标文件 `.text` 为 0，说明“不链接”成立；
  但组件仍由 manifest 下载并编译为静态库（链接脚本中有 `LOAD`），所以 README 的
  “not pulled in” 不准确，离线构建仍需该组件下载。

### 3.5 自检向量的实际内容

3 个内嵌 PCM 向量统计：

| 向量 | 说明（生成器） | RMS | 峰值 | 虚拟设备模型结果 |
| --- | --- | --- | --- | --- |
| TV[0] | 440 Hz 单音 | 6951.0 | 9830 | other (conf 255/256) |
| TV[1] | 220+880 Hz 和弦 | 6553.4 | 12636 | other (conf 255/256) |
| TV[2] | `gen_device_features.py` 选的 MUSAN 音乐片段 | 3.4 | 13 | other (conf 255/256) |

TV[2] 实际是近静音窗口（生成器取所选文件第 1–2 秒），所以自检没有音乐正样本；
`RunSelfTest()` 又只打印结果不判失败，`Start()` 也忽略返回值。该自检能证明设备特征提取器与
训练管线逐位一致，但不能证明模型能检出音乐。

### 3.6 文档/工具不一致

- `README.md:56`：写 “≥2 of the last 6 windows (≈3 s)”；代码
  `song_detector.cpp:55-62` 是 `kVotesToFire=3`、`kVoteWin=6`、`kPeriodMs=500 ms`。
- `Kconfig.projbuild:1063` 把 SFEAT 窗口描述成 “1-second window”；实际 ring 是 1 s
  窗口每 500 ms 评估一次。
- `rec_parse.py:6-7` 兜底 `scale=0.06207883730530739, zp=-14`，随附模型头实际是
  `SONG_IN_SCALE 0.057892151177, SONG_IN_ZP 28`；省略参数时会静默错误反量化。
- `song_features.h` 注释引用不存在的 `ml/song-detector/scripts/gen_device_features.py`。

### 3.7 modifier id 复用风险

`PollDanceTrigger()`（`song_detector.cpp:288-290`）用 `static int s_auto_dance_id` 记住
`ObjectPool::create()` 返回的槽位索引，下次触发前无校验地 `removeModifier(s_auto_dance_id)`。
`stackchan/utils/object_pool.h` 的 `create()` 采用空闲列表立即复用 id，且部分 app
（如 `app_setup/workers/connectivity.cpp:285`、`app_espnow_ctrl.cpp:85`）会
`clearModifiers()`。自上次自动跳舞后池被清空或槽位被新 modifier 复用（如 SpeakingModifier、
BlinkModifier）时，下一次触发会删掉无关 modifier。建议不持久保存裸 id，或在删除前按对象
类型/身份校验，或保证只在同一池生命周期内复用。

### 3.8 其他次要项

- `Start()` 中 `RunSelfTest()` 失败不阻止启动，也不释放已分配的部分 buffer。
- 关闭态 `song_detector.cpp` / `song_features.cpp` 仍生成空对象文件（正常）。
- `song_model_data.h` 注释为 `train.py` 生成，而 README 称交付模型经过 `finetune_dev.py`
  设备音频微调；来源注释与说明不一致（未确认是否影响模型版本）。

## 4. 构建、host test 与虚拟设备结果

### 4.1 Host-level test

`code/` 中的 harness 在 macOS 用 `g++ -O2` 编译 `song_features.cpp`（shim 仅提供
`CONFIG_STACKCHAN_SONG_DETECTOR=1` 与 `heap_caps_malloc -> malloc`），使用 PR 自带
`song_features_data.h` 与 `song_test_vectors.h`：

```text
TV[0] maxdiff=0 ndiff=0/1568
TV[1] maxdiff=0 ndiff=0/1568
TV[2] maxdiff=0 ndiff=0/1568
```

即设备端 C 特征提取器对 3 个预期 int8 图完全一致。

### 4.2 固件构建

- off：PASS，2757/2757，app `3,779,168 B`
- on：PASS，2757/2757，app `4,082,464 B`
- 两次均生成 16 MiB merged 镜像（`12,857,054 B`），
  sha256 见 `evidence/build.txt`
- ESP-IDF v6.1 + xiaozhi v2.5.2 + esp-tflite-micro 1.4.4；PR 自带 xiaozhi patch
  可干净应用到 v2.5.2。

### 4.3 虚拟设备

`stackchan` profile（esp32sim，`m5stack-stackchan`，320x240，peripheral simulated，
service feature `atom-stackchan-microphone-load`）两个镜像都跑到 Launcher，无 Guru/panic。

Feature-on 启动串口：

```text
I (1534) SongDet: starting song detector (min_rms=800)
I (1534) SongDet: interpreter ready: arena used=15512 B
I (1584) SongDet: TV[0] feat int8 maxdiff=0 ndiff=0/1568 -> other (conf 255/256)
I (1624) SongDet: TV[1] feat int8 maxdiff=0 ndiff=0/1568 -> other (conf 255/256)
I (1674) SongDet: TV[2] feat int8 maxdiff=0 ndiff=0/1568 -> other (conf 255/256)
I (1674) SongDet: detector task running on core 1
```

`Interpreter` 实际只用了 15,512 B arena（预留 64 KiB PSRAM）；启动后 10/20/30 s 的
`SystemInfo: free sram: 133203 minimal sram: 67424` 保持一致，未见崩溃或 SRAM 下降。

UI 流程：欢迎页 → Skip → AI.AGENT 启动卡片；点击 AI.AGENT 卡片后进入 APP SETUP 页面
（未绑定/未配置应用），不会启动 xiaozhi 的 `AudioInputTask`，因此无法在虚拟设备上走
`mic -> song::Feed -> 特征 -> 投票 -> DanceModifier` 完整闭环。Feature-off 镜像相同流程，
串口无任何 SongDet 日志。

## 5. 判定与建议

作者需要在合并前处理：

1. Rebase 到当前 main，解决并重生成 `firmware/patches/xiaozhi-esp32.patch`，在 #145 后的
   音频路径重验。
2. 实现对话期间暂停（定义并调用 `SetActive`，在 xiaozhi 会话/播放状态合适的入口切换），
   或删除该声明/说明。
3. 更新 README/Kconfig 的 flash 成本（约 300 KB）与投票阈值/周期描述。
4. 固定 `esp-tflite-micro` 版本并提交 `dependencies.lock`；说明关闭态仍会下载/编译该组件。
5. 修正或移除 `s_auto_dance_id` 裸槽位 id 的跨生命周期使用。
6. 修正 `rec_parse.py` 兜底 scale/zp，并考虑把自检 TV[2] 换成真正的音乐窗口或缩短自检向量。

## 6. 未覆盖项

- 物理 CoreS3/StackChan：`NOT RUN`（无实机验证）
- 真实音乐检测、语音/安静房间误触发、跳舞/音符叠层：`NOT RUN`
- xiaozhi `AudioInputTask` 中的 `Feed()` 实测与对话暂停/资源争用：`NOT RUN`
- MUSAN 训练与 `gen_device_features.py` 复现：`NOT RUN`
- MUSAN CC BY 4.0 署名/嵌入片段合规性：`NOT REVIEWED`
- 未改作者仓库、未 push 上游分支、未关闭 PR。

## 7. 二次复核（2026-12-19 UTC，PR head `a4a5588`）

作者回复称已 rebase 到 `1f49cfe`、补齐 `SetActive`/idle gate、重生成自检向量并放到
`CONFIG_STACKCHAN_SONG_SELFTEST` 后、去掉持久槽位 id、更新 flash 文档、固定依赖版本、
修正 `rec_parse.py` 与阈值措辞。本轮复核结果：

### 7.1 已验证修复

- **Rebase/补丁**：`git merge-tree --write-tree 1f49cfe pr149-v2` 干净；GitHub 状态
  `MERGEABLE / CLEAN`。分别把 main 与 PR 的 `firmware/patches/xiaozhi-esp32.patch` 应用到干净
  的 `xiaozhi-esp32 v2.5.2` 后 diff 两份结果树，差异只有 `main/audio/audio_service.cc` 中
  song 头文件与 `song::Feed()` 两段 hunk；main 既有 #140/#145 hunk（含
  `afe_audio_engine.cc` 绑核）完整保留（PR 只是按字母序移动了该节位置）。
- **对话暂停**：`song_detector.cpp` 定义了 `SetActive()`；`hal.cpp` 的
  `_stackchan_update_task` 每轮按 `hal_bridge::is_xiaozhi_idle()` 调用 `SetActive()`，仅
  idle 时调用 `PollDanceTrigger()`。检测任务 `!s_active` 时跳过 Snapshot/Extract/Infer。
- **自检**：重新生成后 TV[2] 的 PCM RMS=11466.33、peak=27876（旧版 RMS 3.4），
  `SONG_TV_MUSIC_IDX=2`。Host 测试三组 `maxdiff=0 ndiff=0/1568`；`stackchan` 虚拟设备启动
  `SELFTEST=y` 镜像后日志：
  `TV[2] feat int8 maxdiff=0 ndiff=0/1568 -> music (conf 255/256)`，TV[0]/TV[1] 为
  `other (conf 255/256)`，随后 `detector task running on core 1`，无 Guru/panic。
  默认 on 镜像（SELFTEST=n）无 TV 行但任务正常启动；off 镜像 0 条 SongDet。
- **Flash**：off app `3,779,184 B`；on `3,981,424 B`（+`202,240 B` = 197.5 KiB）；on+selftest
  `4,083,056 B`（比 on 多 `101,632 B` = 99.25 KiB）。off ELF 0 个 tflite 符号，on/selftest
  268 个。与 README/Kconfig 的 `~200 KB` / `+~100 KB` 一致。
- **Modifier id**：不再保存 `ObjectPool` 槽位 id；`DanceModifier` 在 8.4 s 时间线结束自毁，
  cooldown 15 s，不会重叠取消或误删其他 modifier。
- **文档/工具**：`rec_parse.py` 默认 `0.057892151176929474 / 28` 与模型头一致；README 改为
  `≥3 of the last 6 windows` 和 music-over-speech 语义。

### 7.2 仍未处理/新发现

1. **Mic tap 的 PCM 实际是交错立体声（code-level verification）**：
   - `firmware/main/hal/board/config.h:8`：`#define AUDIO_INPUT_REFERENCE true`；
   - `xiaozhi-esp32/main/boards/m5stack/core-s3/cores3_audio_codec.cc:18`：
     `input_channels_ = input_reference_ ? 2 : 1` → 2；
   - `AudioService::ReadAudioData(data, 16000, 160)` 按 `samples * input_channels()` 返回
     320 个交错样本（mic + reference；`AudioInputTask` 的 testing 分支专门做了左声道下混，
     而 audio-engine 分支把立体声原样交给引擎）；
   - PR 补丁在 audio-engine 分支插入 `song::Feed(data.data(), data.size())`，但
     `song::Feed()`/`ExtractFeatures()` 约定 16 kHz mono int16、ring 为 16,000 样本。
     结果 ring 以 2 倍速率写入且左右声道交织，1 s 窗口只覆盖 0.5 s 实际时间，模型输入
     与训练/自检管线不一致。需要在 tap 前取左/麦克风声道或先解交织再 `Feed()`。
2. **`dependencies.lock` 未提交**：manifest 仍为 `^1.4.0`，但 `firmware/dependencies.lock`
   没有 `esp-tflite-micro`/`esp-nn` 条目。本地构建解析 `esp-tflite-micro 1.4.4`、
   `esp-nn 1.6.0`，并重写 lock（+38/-13；还顺带升级 esp_jpeg、esp_sccb_intf、
   iot_usbh_cdc、mqtt、usb、usb_host_uvc）。需要提交锁文件（或精确固定版本并提交 lock）。
3. **MUSAN 署名尚未添加**：作者询问 NOTICE 位置；建议在
   `firmware/main/stackchan/song/NOTICE` 增加逐曲目署名并从
   `firmware/main/stackchan/song/README.md` 引用，至少包含 MUSAN 中的具体文件/曲名、作者、
   来源 URL、CC BY 4.0 许可链接，以及“截取/重采样为 1 s 片段嵌入 `song_test_vectors.h`，
   仅 `CONFIG_STACKCHAN_SONG_SELFTEST` 时编译入镜像”的修改说明。模型卡致谢不覆盖仓库
   源码/二进制分发。

### 7.3 本轮构建与虚拟设备记录

- 构建：ESP-IDF v6.1；off/on/selftest 三套均 PASS；merged bin 12,857,054 B，sha256 见
  `evidence/followup/build.txt`。
- 虚拟设备：本机 Device Service `GET /api/v1/devices` 确认 `stackchan` profile
  （esp32sim、m5stack-stackchan、16 MiB Flash、8 MiB PSRAM、ILI9342C 320x240）可用；
  三套镜像分别创建会话并采集串口/截帧，均到达 Launcher、无 Guru/panic，会话以
  `purge=0` 停止。详见 `evidence/followup/virtual-sessions.txt` 与串口摘录。
- 未跑到 xiaozhi `AudioInputTask`/`Feed()`/投票/跳舞闭环（虚拟 AI.AGENT 仍在 APP SETUP
  停止，需要应用绑定/网络），故 mic 立体声问题与完整链路为 `NOT RUN` / code-level。

## 8. 三次复核（2026-12-19 UTC，PR head `c0e454c`）

作者于 `2026-12-19T19:29:10Z` 回复并推送 `c0e454ce4830853318386899bc73fcbee2ef3711`，
称已处理 mic 下混、最小化 lockfile 与 MUSAN 署名/许可替换。复核结果：**三项均已落实，
无剩余阻塞项**；整体仍为 `PARTIAL`（物理硬件与完整音频检测闭环 `NOT RUN`）。

### 8.1 已验证修复

- **Mic 下混**：`firmware/main/hal/board/config.h:8` 的 `AUDIO_INPUT_REFERENCE` 为 `true`，
  `CoreS3AudioCodec::input_channels_` 为 2；`AudioService::ReadAudioData(data,16000,160)`
  在 16 kHz 路径返回 `160 * 2` 个交错样本（AFE `input_format` 为 `MR`，通道 0 为 mic、
  通道 1 为 reference）。新 `song::Feed(samples, count, channels)` 取 `n = count/channels`，
  仅保留 `samples[i*channels]`（通道 0）写入 16 kHz mono ring（每 10 ms 160 样本），
  随后 `audio_engine_->Feed(std::move(data))` 收到未修改的原始缓冲。此结论为
  code-level verification；虚拟 AI.AGENT 仍在 APP SETUP 停止，`AudioInputTask` 未运行。
- **Lockfile**：`git diff main..c0e454c -- firmware/dependencies.lock` 仅增加
  `espressif/esp-tflite-micro`（1.4.4，hash `32d270ad…`）、其依赖
  `espressif/esp-nn`（1.6.0，hash `8fbf80c6…`）、`direct_dependencies` 中
  `espressif/esp-tflite-micro` 一项，以及 `manifest_hash` 更新；其余组件版本与 `idf`
  约束均与 main 一致，未带入上一轮 resolver 的无关升级。ESP-IDF v6.1 重新配置并构建
  后 `firmware/dependencies.lock` 未再被改写（`git status` 干净），说明 manifest_hash
  与锁文件内容匹配。
- **MUSAN 署名/许可**：新增 `firmware/main/stackchan/song/NOTICE`（25 行）并在
  `firmware/main/stackchan/song/README.md` 引用；列出 `music-hd-0044`（hd-classical）、
  Composer Peter Philips、Performer Jon Sayles、United States Public Domain、MUSAN/
  OpenSLR URL 与论文引用，并说明 1 s 重采样片段仅随 `CONFIG_STACKCHAN_SONG_SELFTEST`
  编译进镜像。与 MUSAN `music/hd-classical/LICENSE` 中该曲目条目一致。旧 `music-fma`
  文本已从 `gen_device_features.py` 与生成头中移除；新 TV[2] 与原向量音频不同
  （RMS 6591.8 / peak 29821 vs 旧 11466.3 / 27876）。Host 测试三组均 `maxdiff=0
  ndiff=0/1568`。
- **补丁与构建**：`firmware/patches/xiaozhi-esp32.patch` 对干净 `xiaozhi-esp32 v2.5.2`
  `git apply --check` 通过；与 main patch 的结果树对比仅 `main/audio/audio_service.cc`
  两段 song hunk 差异（新增 include 与 `song::Feed(data.data(), data.size(),
  codec_->input_channels())` 调用），既有 #140/#145 hunk 完整保留；GitHub 状态
  `MERGEABLE / CLEAN`。ESP-IDF v6.1 下 off/on/selftest 构建均 PASS；干净重配的 selftest
  `stack-chan.bin` 4,081,744 B，merged 12,857,054 B，
  sha256 `d050797f5db34252264adeea74d542eedbe58cfde6afe9c72f293ac7df974c85`；
  本轮增量构建 off 3,777,840 B / on 3,981,440 B，与文档 ~200 KB / +~100 KB 一致。
- **虚拟设备自检**：本机 Device Service `stackchan` profile 创建 `SELFTEST=y` 会话
  `eb73dbcdfb464605bba9ce2fa63de333`（firmware_id `73c8fd33…`），串口打印
  `TV[0]/TV[1] -> other (conf 255/256)`、`TV[2] -> music (conf 255/256)` 且三组
  `maxdiff=0 ndiff=0/1568`，随后 `detector task running on core 1`，无 Guru/panic；
  会话以 `purge=0` 停止。

### 8.2 残余项与非阻塞备注

- **非阻塞**：`gen_device_features.py` 在 `music-hd-0044.wav` 不存在时仍回退扫描任意
  MUSAN 音乐文件，未来重新生成测试向量可能再次嵌入非 Public Domain 音频；建议改为
  缺文件即报错退出。
- `NOT RUN`：未下载 MUSAN 音频重放/重跑 `gen_device_features.py`；未进入 xiaozhi
  `AudioInputTask` 实测 mic→`Feed`→投票→DanceModifier 闭环；物理实机未验证；
  未改作者仓库、未 push 上游、未关闭 PR。
- 证据：`evidence/followup3/`。证据等级：`virtual-device validation + host-level test +
  build validation + code-level verification`；物理硬件 `NOT RUN`。


## 9. 最新复核（2026-12-23 UTC，PR head `556162af`）

作者 buttaRahul 回复 Forairaaaaa 的评论，称已修复 `init_once()` 部分分配崩溃与
`Classify()==-1` 时重复计票，并重基到当前 main（含 #147）。本轮对
`556162af869801c156d94ae3833a5645f5a3b177`（父提交 `0ba4c6ba`）复核：
**两项修复与重基均成立，无剩余阻塞项**；整体仍为 `PARTIAL`。

### 9.1 修复验证

- **`init_once()` 部分分配失败（host-level test + code-level verification）**：
  `song_features.cpp:28-80` 引入独立的 `s_init`（已尝试）与 `s_ready`（成功）标志；
  7 个分配任一失败时 `free_scratch()` 释放并清零全部 7 个指针，`s_ready` 保持 false，
  后续 `ExtractFeatures()` 每次直接返回 false。IDF v6.1 `heap_caps_free()` 对 NULL 提前返回
  （`components/heap/heap_caps_base.c:64-67`），因此失败路径释放未分配槽位安全。
  新增 `code/test_alloc_fail.cpp`：用堆 shim 依次让第 0..6 次分配失败，每个用例运行
  3 个窗口并检查返回值与分配/释放计数；ASan+UBSan 下 7/7 PASS（每例 3 次 false、
  7 alloc / 6 free / 0 live block，无 null write/UBSan 报错）。
- **`Classify()==-1` 跳过投票（code-level verification）**：
  `song_detector.cpp:157` 在 `Invoke()!=kTfLiteOk` 时返回 -1 且不读输出张量；
  `song_detector.cpp:268` 在读取 `s_output` 之前 `if (cls < 0) continue;`，因此失败推理
  不会把上一窗口分数重新计入投票。未做运行时 `Invoke()` 失败注入（虚拟 profile 无此注入面）。
- **Rebase 与补丁**：PR 父提交 `0ba4c6ba`（含 #147）；GitHub `MERGEABLE / CLEAN`，
  `git merge-tree --write-tree` 干净。PR 的 `xiaozhi-esp32.patch` 对干净 v2.5.2
  `git apply --check` 通过；与 main patch 结果树 diff 仅 `main/audio/audio_service.cc`
  两段 song hunk（song 头文件 include 与 `song::Feed(...)` 调用），#147 的
  `CoreS3AudioCodec::Read()` 错误处理与其他 main hunk 完整保留（见
  `evidence/followup4/patch-tree-diff.txt`）。
- **上轮 nit**：`gen_device_features.py` 缺 `music-hd-0044.wav` 时改为报错退出，
  相对 `c0e454c` 为 +21/-20；其余数学、模型、测试向量与 lockfile 未变。

### 9.2 构建、host 与虚拟设备

- **构建**：ESP-IDF v6.1，feature-on + `CONFIG_STACKCHAN_SONG_SELFTEST=y` PASS；
  `stack-chan.bin` 4,081,824 B，sha256
  `ee15300faac0c97f9127afd95bb0234f78b8532c31d7742a60332145c344597f`；merged binary
  12,857,054 B，sha256
  `058a8551f05bf648cf43da636072d8ae3a0d7d4cd8a46a1ef64c95d288302777`。
- **Host 对齐**：三组向量仍 `maxdiff=0 ndiff=0/1568`。
- **虚拟设备**：本机 Device Service `stackchan` profile（esp32sim、m5stack-stackchan、
  16 MiB flash / 8 MiB PSRAM）创建会话 `83226649efee409296b1196fb6a5794c`，
  firmware_id `b8260d2964482298daa39b8ac991a62025602f614b56aa18e3bf2651c5bca857`；
  串口打印 `TV[0]/TV[1] -> other`、`TV[2] -> music (conf 255/256)`、三组 `maxdiff=0`、
  `detector task running on core 1`，到达 Launcher，无 Guru/panic；会话 `purge=0` 停止。
  虚拟 AI.AGENT 仍在 APP SETUP 停止，未进入 `AudioInputTask`。

### 9.3 限制与证据

- `NOT RUN`：物理 CoreS3；完整 mic→`Feed()`→投票→`DanceModifier` 闭环；
  设备运行时分配失败/`Invoke()` 失败注入；MUSAN 音频下载与向量重生成。
- 证据：`evidence/followup4/`。证据等级：`virtual-device validation + host-level test +
  build validation + code-level verification`。
- 回复：https://github.com/m5stack/StackChan/pull/149#issuecomment-7982003863（仅一条英文评论，PR 保持 OPEN，未 push 上游分支）。

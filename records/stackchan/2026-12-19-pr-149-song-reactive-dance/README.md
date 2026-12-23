# StackChan PR #149 本地音乐感应跳舞复核

- 日期：`2026-12-19`（初轮–三次复核）/ `2026-12-23`（最新复核，UTC）
- 结果：`PARTIAL`（build + host-level test + virtual-device boot/self-test 通过；三次复核与最新复核均无剩余阻塞项；物理硬件 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/StackChan/pull/149
- GitHub 回复：https://github.com/m5stack/StackChan/pull/149#issuecomment-7872490898
- GitHub 回复（二次复核，`2026-12-19T19:09:08Z`）：https://github.com/m5stack/StackChan/pull/149#issuecomment-7873054828
- GitHub 回复（三次复核，`2026-12-19T19:42:08Z`）：https://github.com/m5stack/StackChan/pull/149#issuecomment-7873520867
- GitHub 回复（最新复核，`2026-12-23`）：https://github.com/m5stack/StackChan/pull/149#issuecomment-7982003863
- 源码版本：最新 PR head `556162af869801c156d94ae3833a5645f5a3b177`（父提交/当前 main `0ba4c6ba3aa3d910c2240466132fadfcd0b8a7f5`，含 #147）；此前复核 head `c0e454c`（父 `1f49cfe`）、`a4a5588`、`3f4a975`
- 上游依赖：`78/xiaozhi-esp32 @ v2.5.2`（`49b4380b`），`espressif__esp-tflite-micro 1.4.4`
- 环境：macOS arm64；ESP-IDF v6.1；本机 Device Service `stackchan` profile（esp32sim、`m5stack-stackchan`、ESP32-S3、16 MiB Flash / 8 MiB PSRAM）

## 最新复核（2026-12-23 UTC，PR head `556162af`）

作者 buttaRahul 回复 Forairaaaaa 的评论，称已修复 `init_once()` 部分分配崩溃与
`Classify()==-1` 时重复计票，并重基到当前 main（含 #147 `CoreS3AudioCodec::Read()` 错误处理）。
m5agent 对 `556162af869801c156d94ae3833a5645f5a3b177` 复核：**两项修复与重基均成立，无剩余阻塞项**；
整体仍为 `PARTIAL`（物理硬件、完整音频检测闭环与失败注入的运行时复现 `NOT RUN`）。

已验证：

- **`init_once()` 部分分配失败**：`song_features.cpp:28-80` 用 `s_init` 标记已尝试、`s_ready` 标记全部
  缓冲就绪；任一分配失败调用 `free_scratch()` 释放并清零全部 7 个指针，`s_ready` 保持 false，
  后续 `ExtractFeatures()` 持续返回 false。IDF `heap_caps_free(NULL)` 为安全 no-op
  （`heap_caps_base.c:64-67`）。Host ASan/UBSan 注入每个分配失败（0..6 共 7 例），每例连续跑 3 个
  窗口：均返回 false、7 次 alloc / 6 次 free / 0 live block，7/7 PASS。属于 host-level test +
  code-level verification，不是 virtual-device validation。
- **`Classify()==-1` 跳过投票**：`song_detector.cpp:157` 在 `Invoke()!=kTfLiteOk` 时返回 -1 且不读写
  输出；`DetectorTask` 在 `song_detector.cpp:268` 以 `if (cls < 0) continue;` 跳过输出读取与投票，
  失败推理不会复用上一窗口分数。此项为 code-level verification，未做运行时 Invoke 失败注入。
- **Rebase 与补丁**：PR 父提交为 `0ba4c6ba`，GitHub `MERGEABLE / CLEAN`；`xiaozhi-esp32.patch`
  对干净 v2.5.2 `git apply --check` 通过，且与 main patch 结果树相比仅 `audio_service.cc` 两段
  song hunk 差异；#147 的 `CoreS3AudioCodec::Read()` 错误处理及其他 main hunk 完整保留。
  本轮 head 相对上次复核 head 还包含上轮已核验的 `gen_device_features.py` 缺 PD 曲目报错改动
  （+21/-20），数学、模型、测试向量与 lockfile 未变。
- **构建与 host 对齐**：ESP-IDF v6.1 feature-on + SELFTEST 构建 PASS，`stack-chan.bin`
  4,081,824 B（sha256 `ee15300faac0c97f9127afd95bb0234f78b8532c31d7742a60332145c344597f`），
  merged 12,857,054 B（sha256 `058a8551f05bf648cf43da636072d8ae3a0d7d4cd8a46a1ef64c95d288302777`）；
  host 特征对齐三组均 `maxdiff=0 ndiff=0/1568`。
- **虚拟设备**：`stackchan` esp32sim 会话 `83226649efee409296b1196fb6a5794c`（firmware_id
  `b8260d2964482298daa39b8ac991a62025602f614b56aa18e3bf2651c5bca857`）启动自检日志
  `TV[2] ... -> music (conf 255/256)`、三组 `maxdiff=0`、`detector task running on core 1`，
  到达 Launcher，无 Guru/panic，会话 `purge=0` 停止。

`NOT RUN`：物理 CoreS3；完整 mic→`Feed()`→投票→`DanceModifier` 闭环（虚拟 AI.AGENT 仍在
APP SETUP 停止）；在虚拟设备上注入分配失败/`Invoke()` 失败；MUSAN 向量重新生成。
证据：`evidence/followup4/`（`build.txt`、`host-test.txt`、`host-test-alloc-fail.txt`、
`patch-tree-diff.txt`、`virtual-sessions.txt`、`serial-selftest-excerpt.txt`、`frames/`）。
证据等级：`virtual-device validation + host-level test + build validation + code-level verification`。

## 三次复核（follow-up 3，PR head `c0e454c`）

作者于 `2026-12-19T19:29:10Z` 回复称已处理 mic 下混、最小化 lockfile 与 MUSAN 署名/许可。
m5agent 对 `c0e454ce4830853318386899bc73fcbee2ef3711` 复核（仍基于 main `1f49cfe`），
**前轮三项均确认修复，无剩余阻塞项**；整体仍为 `PARTIAL`（物理硬件与完整音频检测闭环 `NOT RUN`）。

已验证：

- **Mic 下混到 mono**：`AUDIO_INPUT_REFERENCE=true`（`firmware/main/hal/board/config.h:8`）导致
  `input_channels()==2`；`ReadAudioData(data,16000,160)` 返回 320 个交错样本（AFE 格式为
  `MR`，通道 0 为 mic、通道 1 为 reference）。`song::Feed(samples, count, channels)` 现按
  `channels` 只取 `samples[i*channels]`（通道 0），每 10 ms 写入 160 个 16 kHz mono 样本；
  传给 `audio_engine_->Feed(std::move(data))` 的缓冲未被改写。属于 code-level verification，
  虚拟设备未进入 `AudioInputTask`。
- **Lockfile 最小化提交**：`git diff main..c0e454c -- firmware/dependencies.lock` 仅新增
  `espressif/esp-tflite-micro 1.4.4`、其依赖 `espressif/esp-nn 1.6.0`、`direct_dependencies`
  条目与 `manifest_hash`；其余组件与 `idf` 版本保持 main 的值。ESP-IDF v6.1 重新配置/构建后
  `firmware/dependencies.lock` 保持不变，manifest 与 lock 匹配。
- **MUSAN 署名与 copyleft 替换**：新增 `firmware/main/stackchan/song/NOTICE` 并由 song README
  引用；内容与 MUSAN `music/hd-classical/LICENSE` 中 `music-hd-0044` 条目一致
  （Composer: Peter Philips；Performer: Jon Sayles；License: Public Domain）。旧
  `music-fma` 引用已移除，新 TV[2] 音频与原向量不同（RMS 6591.8 vs 11466.3），自检仍
  `TV[2] maxdiff=0 ndiff=0/1568 -> music (conf 255/256)`。
- **补丁/构建**：`firmware/patches/xiaozhi-esp32.patch` 对干净 `xiaozhi-esp32 v2.5.2`
  `git apply --check` 通过；与 main patch 打补丁后的结果树相比，仅 `audio_service.cc` 两段
  song hunk 差异，既有 #140/#145 hunk 完整保留；GitHub `MERGEABLE / CLEAN`。off/on/selftest
  三套 ESP-IDF v6.1 构建均 PASS；selftest `stack-chan.bin` 4,081,744 B，merged 12,857,054 B
  sha256 `d050797f5db34252264adeea74d542eedbe58cfde6afe9c72f293ac7df974c85`。
- **虚拟设备**：`stackchan` esp32sim 会话 `SELFTEST=y` 启动后自检三组向量逐位一致、TV[2]
  判 music 255/256，`detector task running on core 1`，无 Guru/panic，会话 `purge=0` 停止。

非阻塞备注：`gen_device_features.py` 在 `music-hd-0044.wav` 缺失时仍会回退扫描任意 MUSAN
音乐文件，后续重新生成向量时可能再次嵌入非 PD 音频；可改为缺文件即报错。`NOT RUN`：
下载 MUSAN 重放/重生成向量、完整 mic→`Feed`→投票→跳舞闭环、实机。

证据：`evidence/followup3/`（`build.txt`、`host-test.txt`、`virtual-sessions.txt`、
`serial-selftest-excerpt.txt`、`frames/selftest-01-welcome.png`）。证据等级：
`virtual-device validation + host-level test + build validation + code-level verification`；
物理硬件 `NOT RUN`。

## 二次复核（follow-up，PR head `a4a5588`）

作者于 `2026-12-19T18:55:21Z` 回复并推送修订，m5agent 对 `a4a5588ea00f9298f4670aadbaaa1ed4690251be`
重新复核（仍基于 main `1f49cfe`）。结果仍为 `PARTIAL`。

已验证的修复：

- Rebase 与补丁：`git merge-tree` 干净；分别对干净的 `xiaozhi-esp32 v2.5.2` 应用 main patch
  与 PR patch 后对比结果树，差异仅 `main/audio/audio_service.cc` 的两段 song hunk；
  main 既有 hunk（含 #140/#145，包括 `afe_audio_engine.cc` 绑核）完整保留。
- 对话暂停：`SetActive()` 已有定义；`hal.cpp` 的更新任务按
  `hal_bridge::is_xiaozhi_idle()` 调用 `SetActive()`，且仅 idle 时调用 `PollDanceTrigger()`。
- 自检：`CONFIG_STACKCHAN_SONG_SELFTEST=y` 镜像在 `stackchan` 虚拟设备启动后
  `TV[2] maxdiff=0 ndiff=0/1568 -> music (conf 255/256)`，TV[0]/TV[1] 仍为 `other`，
  三组特征逐位一致；默认 on 镜像（SELFTEST=n）无 TV 行，任务正常启动。
- Flash：实测 app off `3,779,184 B`、on `3,981,424 B`（+`202,240 B`，197.5 KiB）、
  on+selftest `4,083,056 B`（比 on 多 `101,632 B`，99.25 KiB）。与文档 ~200 KB / +~100 KB 一致。
- 已去掉持久化的 ObjectPool 槽位 id；Dance 时长 8.4 s < 15 s cooldown 且会自毁。
- `rec_parse.py` 默认 scale/zp 已对齐模型头；README 投票阈值已改为 3/6。

仍需处理：

1. **Mic tap 实际传入交错立体声**：`firmware/main/hal/board/config.h:8` 的
   `AUDIO_INPUT_REFERENCE` 为 `true`，CoreS3 codec 的 `input_channels_` 为 2；
   `ReadAudioData(data, 16000, 160)` 返回 320 个交错样本（mic + reference，10 ms）。
   PR patch 把 `data.data(), data.size()` 直接传给假设 16 kHz mono 的 `song::Feed()`，
   导致环形缓冲等效 2 倍采样率且左右声道交织，模型输入与训练管线不一致。应在 tap 前
   像 audio-testing 分支那样取左/麦克风声道（或解交织）再 `Feed()`。此项为 code-level
   verification，完整音频路径未在虚拟设备跑到。
2. **`dependencies.lock` 仍未提交**：manifest 已改为 `^1.4.0`，但 PR 未更新
   `firmware/dependencies.lock`；本地构建解析 `esp-tflite-micro 1.4.4` 与 `esp-nn 1.6.0`，
   并改写 lock（+38/-13，顺带升级了若干无关组件）。需提交锁文件更新（或精确固定版本并更新 lock）。
3. **MUSAN CC BY 4.0 署名**：建议在功能目录新增 `firmware/main/stackchan/song/NOTICE`，
   并在 `firmware/main/stackchan/song/README.md` 引用，列出具体 MUSAN 曲目/文件、作者、
   来源链接、许可链接，以及“截取/重采样为 1 秒片段嵌入 `song_test_vectors.h`（仅在
   SELFTEST 编译进镜像）”的说明；模型卡致谢不能替代仓库内对嵌入片段的署名。

证据：`evidence/followup/`（`build.txt`、`host-test.txt`、`virtual-sessions.txt`、
`serial-*-excerpt.txt`、`frames/`）。证据等级：`virtual-device validation + host-level test +
build validation + code-level verification`；物理硬件与完整检测闭环 `NOT RUN`。

## 首轮结论（head `3f4a975`）

PR 是可选的设备端音乐检测/跳舞功能：默认关闭，打开后从 xiaozhi mic PCM 抽样、做
log-mel 特征、跑 int8 TFLite-Micro 分类，命中后触发 DanceModifier、Happy 表情和音符叠层。
本轮复核确认功能能构建并在 `stackchan` 虚拟设备上启动自检，但**不建议按当前版本合并**：

- PR 与当前 main 在 `firmware/patches/xiaozhi-esp32.patch` 上存在合并冲突（分支基于 `28b9f0c`，
  main 已到 `1f49cfe`，中间 #145/#140 改过同一文件），需要 rebase 并重生成内层 patch；
  单独检查 PR 新增的 `audio_service.cc` 两段 hunk 仍可干净应用到当前 main 已打补丁的
  v2.5.2 树。
- “对话时暂停检测”没有实现：`song_detector.h:30` 声明了 `SetActive(bool)`，但
  `CONFIG_STACKCHAN_SONG_DETECTOR` 分支没有定义它，整个 PR 也没有调用点；`s_active` 恒为 true。
  一旦有人调用还会链接失败。
- Flash 开销与文档不符：实测 app 从 `3,779,168 B`（关闭）增至 `4,082,464 B`（开启），
  增量 `303,296 B`（296.2 KiB），而 README/Kconfig 写的是 `~30 KB`。其中内嵌测试向量
  `song_test_vectors.h` 占 100,704 B、特征表 34,944 B、模型 26,312 B，其余为链接进来的
  TFLite 代码。
- 启动自检的 3 个测试向量全部被判为 `other (conf 255/256)`；其中注释称为 “real music”
  的 TV[2] 实际是近静音片段（RMS 3.4、峰值 13），自检没有覆盖音乐正样本。
- `esp-tflite-micro` 在 `idf_component.yml:131` 用 `"*"` 声明且 PR 未更新
  `dependencies.lock`；关闭功能时该组件仍会被下载/编译成静态库（只是不链接进最终镜像），
  README 的 “not pulled in” 不准确。
- 其余问题：README 投票阈值写 `≥2/6` 而代码是 3 票且每 500 ms 评估一次；
  `s_auto_dance_id` 保存裸 ObjectPool 槽位 id，跨 `clearModifiers()`/槽位复用后可能删掉
  别的 modifier；`rec_parse.py` 兜底 scale/zp 与随附模型头不一致。

证据等级为 **virtual-device validation + host-level test + build validation**；物理
CoreS3/StackChan 上的真实音乐/语音/安静环境与跳舞动作 `NOT RUN`。

## 关键证据（首轮）

- Host test：`evidence/host-test.txt`；C 特征提取器对 3 个内嵌预期特征图 `maxdiff=0`、
  `ndiff=0/1568`。
- 构建与冲突：`evidence/build.txt`；off/on 均 `2757/2757` 构建通过；off ELF 0 个 tflite
  符号，on ELF 268 个；app 增量 `303,296 B`；merge-tree 在 xiaozhi patch 冲突。
- 虚拟设备：`evidence/virtual-sessions.txt`、`evidence/serial-on-boot-excerpt.txt`、
  `evidence/serial-off-boot-excerpt.txt`；on 版启动打印 6 条 `SongDet` 日志且无
  Guru/panic；off 版 0 条 `SongDet` 日志。
- 截图：`evidence/frames/`（on 版欢迎页、AI.AGENT 启动卡片、APP SETUP 页；off 版欢迎页）。

## 文件

- `report.md`：完整复核报告
- `run.json`：结构化记录
- `code/`：host 特征提取器对齐测试、分配失败注入测试（`test_alloc_fail.cpp`）与最小 shim
- `evidence/`：host test、构建对比、串口摘录与虚拟设备截图
- `evidence/followup/`：二次复核的构建/补丁/依赖证据、host test、三套虚拟设备会话与截图
- `evidence/followup3/`：三次复核的补丁、依赖 lockfile、host test、虚拟设备自检串口与截图
- `evidence/followup4/`：最新复核的 rebase/patch 对比、host 分配失败注入、虚拟设备自检串口与截图

## 未覆盖项

- **物理硬件 `NOT RUN`**：未在 CoreS3/StackChan 实机验证检测准确率、语音/安静房间误触发、
  跳舞动作与音符叠层效果，也不复现作者的实机陈述。
- **完整检测闭环 `NOT RUN`**：虚拟设备的 AI.AGENT 需要网络/应用绑定，未进入 xiaozhi
  `AudioInputTask`，因此没有实际 mic 取样、没有 `Feed()`/SFEAT 日志、没有触发过跳舞。
- **音频管线争用/暂停 `NOT RUN`**：首轮确认 `SetActive` 未实现；二次复核确认实现已接线，
  但未做运行期测量。
- **训练管线 `NOT RUN`**：未下载 MUSAN、未重训或复现 `gen_device_features.py` 的
  `PARITY_OK`（只验证了设备 C 提取器对随附测试向量逐位一致）。
- **失败注入运行时复现 `NOT RUN`**：`init_once()` 分配失败与 `Classify()==-1` 仅在 host shim / 源码级验证；虚拟 `stackchan` profile 不提供堆分配或 TFLite `Invoke()` 失败注入。
- **授权/来源复核 `PARTIAL`**：三次复核确认 `NOTICE` 与 MUSAN `music/hd-classical/LICENSE`
  中 `music-hd-0044`（Peter Philips / Jon Sayles / Public Domain）一致，旧 `music-fma` 引用
  已移除；但未下载 MUSAN 音频重放或重跑 `gen_device_features.py`。

# StackChan PR #149 本地音乐感应跳舞复核

- 日期：`2026-12-19`（UTC）
- 结果：`PARTIAL`（build + host-level test + virtual-device boot/self-test 通过；发现需修复项；物理硬件 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/StackChan/pull/149
- GitHub 回复：https://github.com/m5stack/StackChan/pull/149#issuecomment-7872490898
- GitHub 回复（二次复核，`2026-12-19T19:09:08Z`）：https://github.com/m5stack/StackChan/pull/149#issuecomment-7873054828
- 源码版本：`m5stack/StackChan @ 3f4a975ea2fd950a664cb9407dcf68567bcade0a`（PR head；父提交 `28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400`；当前 main `1f49cfe8a7e77130f996eaeeeef251fe644f9d7e`）
- 上游依赖：`78/xiaozhi-esp32 @ v2.5.2`（`49b4380b`），`espressif__esp-tflite-micro 1.4.4`
- 环境：macOS arm64；ESP-IDF v6.1；本机 Device Service `stackchan` profile（esp32sim、`m5stack-stackchan`、ESP32-S3、16 MiB Flash / 8 MiB PSRAM）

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
- `code/`：host 特征提取器测试与最小 shim
- `evidence/`：host test、构建对比、串口摘录与虚拟设备截图
- `evidence/followup/`：二次复核的构建/补丁/依赖证据、host test、三套虚拟设备会话与截图

## 未覆盖项

- **物理硬件 `NOT RUN`**：未在 CoreS3/StackChan 实机验证检测准确率、语音/安静房间误触发、
  跳舞动作与音符叠层效果，也不复现作者的实机陈述。
- **完整检测闭环 `NOT RUN`**：虚拟设备的 AI.AGENT 需要网络/应用绑定，未进入 xiaozhi
  `AudioInputTask`，因此没有实际 mic 取样、没有 `Feed()`/SFEAT 日志、没有触发过跳舞。
- **音频管线争用/暂停 `NOT RUN`**：首轮确认 `SetActive` 未实现；二次复核确认实现已接线，
  但未做运行期测量。
- **训练管线 `NOT RUN`**：未下载 MUSAN、未重训或复现 `gen_device_features.py` 的
  `PARITY_OK`（只验证了设备 C 提取器对随附测试向量逐位一致）。
- **授权/来源复核 `NOT REVIEWED`**：TV[2] 来自 MUSAN 音乐文件的 1 秒片段；二次复核确认
  PR 尚未添加 NOTICE/署名，已建议具体位置与内容。

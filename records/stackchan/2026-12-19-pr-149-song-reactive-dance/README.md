# StackChan PR #149 本地音乐感应跳舞复核

- 日期：`2026-12-19`（UTC）
- 结果：`PARTIAL`（build + host-level test + virtual-device boot/self-test 通过；发现需修复项；物理硬件 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/StackChan/pull/149
- GitHub 回复：https://github.com/m5stack/StackChan/pull/149#issuecomment-7872490898
- 源码版本：`m5stack/StackChan @ 3f4a975ea2fd950a664cb9407dcf68567bcade0a`（PR head；父提交 `28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400`；当前 main `1f49cfe8a7e77130f996eaeeeef251fe644f9d7e`）
- 上游依赖：`78/xiaozhi-esp32 @ v2.5.2`（`49b4380b`），`espressif__esp-tflite-micro 1.4.4`
- 环境：macOS arm64；ESP-IDF v6.1；本机 Device Service `stackchan` profile（esp32sim、`m5stack-stackchan`、ESP32-S3、16 MiB Flash / 8 MiB PSRAM）

## 结论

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

## 关键证据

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

## 未覆盖项

- **物理硬件 `NOT RUN`**：未在 CoreS3/StackChan 实机验证检测准确率、语音/安静房间误触发、
  跳舞动作与音符叠层效果，也不复现作者的实机陈述。
- **完整检测闭环 `NOT RUN`**：虚拟设备的 AI.AGENT 需要网络/应用绑定，未进入 xiaozhi
  `AudioInputTask`，因此没有实际 mic 取样、没有 `Feed()`/SFEAT 日志、没有触发过跳舞。
- **音频管线争用/暂停 `NOT RUN`**：`SetActive` 未实现的事实在代码层确认，未做运行期测量。
- **训练管线 `NOT RUN`**：未下载 MUSAN、未重训或复现 `gen_device_features.py` 的
  `PARITY_OK`（只验证了设备 C 提取器对随附测试向量逐位一致）。
- **授权/来源复核 `NOT REVIEWED`**：TV[2] 来自 MUSAN 音乐文件的 1 秒片段，是否满足
  CC BY 4.0 署名要求未确认。

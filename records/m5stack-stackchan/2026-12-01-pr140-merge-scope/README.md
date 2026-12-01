# StackChan #140：合并面的更正与默认路径残留

- 日期：`2026-12-01`
- 结果：`REVIEW`（只读源码核对；无构建、无运行时、无实机）
- 工作类型：`pr_review`
- 问题来源：[m5stack/StackChan#140](https://github.com/m5stack/StackChan/pull/140) 作者 pkh31337 2026-12-01T12:20:13Z 评论
- 源码版本：`pkh31337/StackChan@42b7dc2700545114e421950367573b5142dbb41c`（PR head）与
  `m5stack/StackChan@28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400`（base），
  `firmware/patches/xiaozhi-esp32.patch` 作用于 `78/xiaozhi-esp32@49b4380b3faa0ceadd28a3e78aaf0f311c46c57e`（v2.5.2）

## 结论

上一轮我把“摄像头、OTA 绑定、I²C、WiFi 配置改动会随默认关闭一起合入”当成这个 PR 的增量，
这是错的：这些段落来自 base 分支，PR 前后的 patch 段落逐字节一致。**该说法撤回。**

PR 相对 base 的增量只有五处，其中四处全部挂在 `CONFIG_STACKCHAN_AI_AUDIO_TRIAL` 或
`CONFIG_STACKCHAN_AI_AUDIO_METRICS` 下（两个 Kconfig 均为 `default n`），
**唯一无条件的行为改动是 `CoreS3AudioCodec::Read()` 读失败时返回 0 而不是请求的样本数**，
即作者所说的“麦克风修复默认生效”。合并面问题因此收敛为这一个改动。

该改动的调用链：`Read()==0` → `AudioCodec::InputData` 返回 false → `ReadAudioData` 返回 false →
`AudioInputTask` 走既有的 `vTaskDelay(10 ms)` 分支。所以持续失败时每次丢 10 ms 输入且不会空转；
`last_input_time_` 只在成功读时刷新，持续失败会让输入在 `AUDIO_POWER_TIMEOUT_MS` 后被停机，
下次 `ReadAudioData` 再打开。作者只在板上复现了读错误本身，**去掉“未读缓冲区被当数据喂入”是否
改善可听的断续，仍未测量**。

## 关键证据

- 段落比对：`evidence/section-compare.txt`（15 个段落，`esp_video.cc/h`、`i2c_device.cc/h`、
  `wifi_board.h`、`ota.cc/h`、`application.h`、`cores3_audio_codec.h` 两侧 SHA256 相同）。
- 增量与守卫清单：`evidence/guard-inventory.md`。
- 原始 patch：`evidence/base.patch`（SHA256 `cf80e381…9482ce`）、`evidence/head.patch`
  （SHA256 `f933c8da…d42813`）。
- 作者链接的 base patch 第 101 行正是 `esp_video.cc` 段落的起点，与“已在 base”一致。
- `firmware/main/Kconfig.projbuild@42b7dc27`：`STACKCHAN_AI_AUDIO_TRIAL` 与
  `STACKCHAN_AI_AUDIO_METRICS` 均 `default n`。

## 目录

- `report.md`：比对方法、增量逐项判读与限制
- `run.json`：结构化记录
- `evidence/`：段落哈希、守卫清单、两份原始 patch

## 未覆盖项

- 本轮没有构建、没有虚拟设备运行：`stackchan` profile 能启动并初始化 codec，但没有 AI.AGENT
  传输与音频通路，增量里也没有可被它观测到的行为。
- 实机、第二台 CoreS3、扬声器录音、`esp_codec_dev_read` 在真实 I²C/TDM 下的失败率：`NOT RUN`。
- 摄像头/OTA/I²C/WiFi 段落虽与本 PR 无关，其正确性未评审。

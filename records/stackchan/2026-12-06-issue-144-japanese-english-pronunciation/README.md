# StackChan Issue #144 v1.6.2 英文按日语发音

- 日期：`2026-12-06`
- 结果：`REVIEW`
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/StackChan/issues/144
- GitHub 回复：https://github.com/m5stack/StackChan/issues/144#issuecomment-7451132528
- 源码版本：`m5stack/StackChan @ 28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400`（main，v1.6.2）
- 环境：macOS；只读 clone；本机 Device Service 设备列表只读查询；未使用任何 xiaozhi 账号凭据

## 结论

v1.6.2 固件不参与 TTS 的发音选择：它只把服务端下发的 Opus 音频包送进解码队列，并显示
`tts/sentence_start` 文本。App 在 Agent Setting 中把 Language 和音色作为 agent 的 `language`
与 `tts_voice` 提交，语言列表来自 `GET /api/user/tts-list` 的 `tts_voices` key。作者的 A/B
测试（同一模型和音色，只改 Language）把变量定位到该 `language` 值，而不是固件音频路径。

因此不能确认这是 v1.6.2 固件回归；发音由服务端 TTS 的语言/音色决定。结论层级为
**code-level verification**；硬件与虚拟设备均 `NOT RUN`。服务端 TTS 实现不在本仓库内，
v1.5.1 与 v1.6.2 之间的服务端差异无法从公开源码确认。

## 关键证据

- 固件只播音频、只显示文本：`xiaozhi-esp32 v2.5.2 main/application.cc:554-558`（音频入解码队列）、
  `:619-661`（`tts` 状态与 `sentence_start` 文本）；hello 只含 audio_params：
  `main/protocols/websocket_protocol.cc:199-222`。
- v1.6.2 依赖与改动范围：`firmware/repos.json:17-22` 固定 `xiaozhi-esp32 v2.5.2`；
  `firmware/patches/xiaozhi-esp32.patch` 无 language/TTS 合成改动（仅 `Lang::Strings` 资源引用）。
- App 提交 language/voice：`app/lib/view/popup/edit_agent.dart:203`、
  `app/lib/model/XiaoZhi/agent_create.dart:66`、`app/lib/util/xiao_zhi_util.dart:363-367`。
- 语言列表来源：`app/lib/model/XiaoZhi/tts_list.dart:18-37`；`edit_agent.dart:85-100`。
- 服务端 agent 配置字段：`server/internal/model/xiaozhi/agent.go:68-82`。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/source-refs.md`：带 commit 与行号的源码片段
- `evidence/tts-list-probe.md`：语音目录未认证探测记录

## 未覆盖项

- 硬件验证 `NOT RUN`：本机没有 CoreS3 / StackChan DUT，无法实机听取 TTS 并比对 v1.5.1。
- 虚拟设备验证 `NOT RUN`：本机存在 `stackchan` profile（`simulated`、ILI9342C 320×240、touch），
  但它只复现设备侧播放路径，没有绑定 xiaozhi agent/音色，也无法判断音素；发音在云端 TTS 生成。
- 服务端 TTS 内部行为 `NOT RUN`：xiaozhi.me 的 TTS 实现不在本仓库，无法确认其 `language`
  处理是否在 v1.5.1 → v1.6.2 之间变化。
- 未构建/运行 Flutter App；未读取真实语音目录（401，无账号令牌）。

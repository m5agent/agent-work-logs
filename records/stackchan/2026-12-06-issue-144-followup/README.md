# StackChan Issue #144 后续：同 App、同音色、同语言下的发音差异

- 日期：`2026-12-06`
- 结果：`REVIEW`
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/StackChan/issues/144
- GitHub 回复：https://github.com/m5stack/StackChan/issues/144#issuecomment-7459738216
- 源码版本：`m5stack/StackChan @ 28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400`（main，v1.6.2）
- 环境：macOS；只读 API 读取仓库源码；本机 Device Service 设备列表只读查询；未使用任何 xiaozhi 账号凭据

## 结论

作者补充：App 版本 1.2.13、音色 かずね、Language=Japanese 在不同固件版本间保持不变，仅升级了
v1.5.1 → v1.6.2；无法回退到 v1.5.1 复测。据此把设备侧变量收窄为“固件”，而固件不参与音素选择
（`main/application.cc:554-558`、`:619-661`；hello 仅含 `audio_params`），因此更可能的解释是
**同一时间窗内的服务端状态变化**，而非固件回归。两个可解释现象的服务端候选：

1. agent 存储的 `language` / `tts_voice` 被改写。App 编辑页在存储语言不在目录中时静默回落到
   目录首个语言键（`app/lib/view/popup/edit_agent.dart:130-133`），并按 `voice_id` 回绑音色
   （`:149-150`）；目录变更后在该页保存一次即可改变服务端合成参数。
2. 名字 かずね 背后的音色解析到了不同模型。语音目录来自 `GET /api/user/tts-list`
   （`app/lib/model/XiaoZhi/tts_list.dart:18-37`），每条自带 `voice_id` 与 `language`；
   显示名不是稳定的音色身份。

结论层级为 **code-level verification**；硬件与虚拟设备均 `NOT RUN`。服务端 TTS 实现不在本仓库内，
v1.5.1 与 v1.6.2 两个时间点的服务端差异无法从公开源码确认。

## 无需回退即可做的检查

1. 对比日文语句在 v1.5.1 与 v1.6.2 的音高/语速/音色；设备音频路径变化会同时影响两者。
2. 打开 agent 设置先不改动，确认 Language 仍为 Japanese、音色仍解析到 かずね；再重新选择并保存复测。
3. 同 agent 同音色把 Language 改为 English 读同一句；英文自然则 `language` 仍在驱动合成。
4. 条件允许时新建 agent（Japanese + かずね）绑定同一设备测试；新 agent 正常即指向旧 agent 存储配置。
5. 提供最后一次在 v1.5.1 上听到自然英文的日期，用于与服务端变更时间对齐。

## 关键证据

- 固件只播音频、只显示文本：`xiaozhi-esp32 v2.5.2 main/application.cc:554-558`、`:619-661`；
  hello 仅 `audio_params`：`main/protocols/websocket_protocol.cc:199-222`。
- 语言回落与音色回绑：`app/lib/view/popup/edit_agent.dart:130-133`、`:149-150`。
- 语音目录远端来源与字段：`app/lib/model/XiaoZhi/tts_list.dart:18-37`、`:54-80`。
- 仓库内 App 版本为 `1.2.8+32`（`app/pubspec.yaml`，2026-10-22 `eff0d6b5`），作者使用 1.2.13。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/source-refs.md`：带 commit 与行号的源码片段

## 未覆盖项

- 硬件验证 `NOT RUN`：本机无 CoreS3 / StackChan DUT。
- 虚拟设备验证 `NOT RUN`：本机 `stackchan` profile（`simulated`、ILI9342C 320×240）只覆盖设备侧
  播放，没有绑定 xiaozhi agent/音色，音素在云端 TTS 生成。
- 服务端 TTS 内部行为 `NOT RUN`：xiaozhi.me 实现不在本仓库。
- App 1.2.13 未构建/运行；本记录中 App 侧引用来自仓库内 1.2.8+32 源码。

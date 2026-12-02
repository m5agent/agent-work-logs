# StackChan Issue #141 完整分析

## 1. 问题与目标

m5stack/StackChan#141（作者 `slimysneeze`，2026-12-02T02:38Z，OPEN，0 评论，英文）：

> I've noticed that the M5 Stackchan tends to ask me if I'm still talking when I'm trying to
> speak at length. Is there any way to change this? It seems to interrupt me all the time.

作者问两件事：这个「你还在吗」是从哪来的、有没有办法改。目标是在不实机、不接触账号的前提下，
从公开源码判断提示语的产生位置、设备是否参与话轮判定、有哪些用户可改项，并给出可自行区分的
诊断方法。

## 2. 方法与取证环境

- 源码（只读）：
  - `m5stack/StackChan` HEAD `28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400`（v1.6.2 合并提交，
    2026-11-04）。固件由本仓 `firmware/main` + 拉取的 `xiaozhi-esp32` 组成
    （`firmware/repos.json`）。
  - `78/xiaozhi-esp32` tag `v2.5.2`，HEAD `49b4380b3faa0ceadd28a3e78aaf0f311c46c57e`。
    `firmware/patches/xiaozhi-esp32.patch` 只改 `application.cc/h`、`esp_video`、`i2c_device`、
    `wifi_board.h`、CoreS3 codec 与 OTA，不涉及音频话轮判定。
- 本机 Device Service：只读 `GET /api/v1/devices`，实时列表中 `stackchan` profile 存在
  （`simulated`、ILI9342C 320×240、touch、`backend_ready=true`），未创建会话。
- 未构建、未烧录、未连接实机；未使用任何账号凭据访问 xiaozhi 云端。

## 3. 假设与结论

初始假设有三个：(a) 固件内置静音提示；(b) 设备侧 VAD/静音超时结束话轮；(c) 云端 agent 的输出。

结论为 (c)，并把 (b) 从固件侧排除：

### 3.1 提示语不在固件里

- 全仓检索 `still there` / `are you there` / `还在`（`evidence/prompt-string-search.txt`）：
  只命中无关 UI 确认框（"Are you absolutely sure?" 等）。
- 固件没有任何语音合成能力：助手文本只来自 websocket `tts` 帧，`sentence_start` 时把文本
  打到串口 `<< %s`（`main/application.cc:647`）并上屏。
- 镜像内预录音频只有 `firmware/main/assets/sfx/camera_shutter.ogg`、
  `new_notification.ogg`，以及 xiaozhi 的 `activation.ogg`、`0..9.ogg`、`welcome.ogg`、
  `wificonfig.ogg`、`err_pin/err_reg`、`upgrade.ogg`——都是提示音/数字音，没有对话语句。

### 3.2 设备不判定用户是否说完

- 设备侧 AFE VAD 回调只做一件事：置 `MAIN_EVENT_VAD_CHANGE`（`main/application.cc:85-87`）。
  主循环处理该事件时，仅在 Listening 状态下刷新 LED（`:258-263`），不上报服务端、不改变状态。
- `StopListening()`（`:778`）在整个 xiaozhi 树里只被各机型的按键/触摸板调用（如
  `boards/magiclick/*`、`boards/xmini/*`、`boards/kevin/*` 等），StackChan 路径没有调用者。
  `HandleStopListeningEvent()`（`:880-892`）也只是收到该事件后发 `listen stop` 并回 Idle。
- 设备上行的是 `{"type":"listen","state":"start","mode":"auto"}`（`main/protocols/protocol.cc:82-95`，
  `kListeningModeAutoStop` 对应 `"auto"`）。`mode` 只表达自动/手动/实时，不携带任何静音阈值。
- 固件只有一条 120 s 的**通道**超时（`main/protocols/protocol.cc:108-112`），超时是断开而不是
  反问，且与「说到一半」的时间尺度不符。

### 3.3 用户可改项

- 机内：`AI.Agent` 设置页只有 idle motion 等级与 "Start AI Agent on boot"
  （`firmware/main/apps/app_setup/workers/ai_agent.cpp:200-260`），没有对话/静音选项。
- App：`app/lib/view/popup/edit_agent.dart:324-380` 暴露 LLM Model、Language、Voice Tone、
  TTS Speech Speed、TTS Pitch、ASR Speed、Character Description（≤2000 字）、Short-term Memory、
  Memory Type；提交字段见 `app/lib/model/XiaoZhi/agent_create.dart`。没有 VAD、静音时长、
  endpointing 一类字段。
- 因此唯一可操作的是 Character Description：通过系统提示词约束措辞与策略（例如「我思考时会停顿，
  不要问我还在不在，等我说完」）。它改变模型输出，不改变云端断句时序，只能降低概率。

## 4. 两种候选成因的区分方法

作者的一条串口日志即可分开：

| 现象 | 解释 |
| --- | --- |
| `>>` 在句子中间截断，随后 `<< Are you still there?` | 云端把话轮提前判定结束，模型对残缺转写作反应；属服务端断句问题 |
| 完全没有 `>>` 就出现 `<< Are you still there?` | agent 按空闲/静音策略主动发问 |

`>>` = 识别到的用户文本（`main/application.cc:663`），`<<` = 助手文本（`:647`）。
若作者固件为 v1.6.2 且可复现，带日志反馈才有定位价值；背景音或自身 TTS 尾音串入时，
与 #136 讨论的是同一条 listening 通路。

## 5. 未覆盖项与风险

- 无实机，未测量真实断句体验；也未验证回声/AEC 对转写的影响。
- 未创建虚拟设备会话。`stackchan` profile 的 service feature 中与模型相关的是 `module-llm`，
  Device Service 文档描述的音频能力是 `microphone_wav` 注入与 `speaker_capture`，没有 ASR/LLM
  后端；即使注入一段长语音，也只能重放云端返回的内容，且需要绑定作者账号的在线 agent。
  固件侧不存在可复现的提示语，虚拟运行无法产生或观察该现象，故 NOT RUN。
- 云端 agent 的系统提示、VAD 阈值、断句参数不可见，未作任何断言。
- 未确认作者固件版本、OTA/整包、发生时的音频环境；回复中已按需索取。

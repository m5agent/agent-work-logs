# StackChan Issue #141 「说话过程中被问还在不在」——提示语来源与可改项

- 日期：`2026-12-02`
- 结果：`REVIEW`
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/StackChan/issues/141
- GitHub 回复：https://github.com/m5stack/StackChan/issues/141#issuecomment-7333166241
- 源码版本：`m5stack/StackChan @ 28b9f0c`（v1.6.2）；`78/xiaozhi-esp32 @ v2.5.2`（`49b4380`）
- 环境：macOS，只读源码检视；未连接实机；本机 Device Service 有 `stackchan` profile（simulated，未创建会话）

## 结论

作者描述的「说到一半被反问还在不在」不是固件内置提示语，也不是设备侧的静音超时：

1. 助手说的每一句话都由云端 agent 以 websocket `tts` 帧下发，固件只负责播放；v1.6.2 源码中
   不存在该提示语，镜像内预录音频只有快门/通知两个音效和 xiaozhi 的激活数字音。
2. 设备不判定用户话轮结束。设备侧 VAD 回调只置事件位并刷新 LED
   （`main/application.cc:85-87`、`:258-263`）；`StopListening()` 在 StackChan 路径上无人调用，
   只被其他机型的按键板接入（`:778`、`:880-892`）。上行的 `listen start` 明确声明
   `"mode":"auto"`（`main/protocols/protocol.cc:82-95`），断句与回复文本由云端决定。
3. 固件和 App 都没有对应开关：机内 AI.Agent 设置只有 idle motion 与开机自启
   （`firmware/main/apps/app_setup/workers/ai_agent.cpp:200-260`）；App 的 agent 编辑器只有
   模型/语言/音色/TTS 语速音高/ASR speed/Character Description/记忆
   （`app/lib/view/popup/edit_agent.dart:324-380`、`app/lib/model/XiaoZhi/agent_create.dart`）。

因此该提示语属于云端 agent 的输出（自身对话策略，或话轮被提前判定结束后对残缺转写的反应）。
目前唯一可改的是 App 里的 Character Description（系统提示词，≤2000 字），它可以改变措辞与策略，
但改不了服务端的断句时序。

证据等级为 code-level verification；实机与虚拟设备上的对话复现均 NOT RUN。

## 关键证据

- 提示语检索（两仓库均为空命中，除无关 UI 确认框）：`evidence/prompt-string-search.txt`
- VAD/话轮/协议/日志行号摘录：`evidence/code-refs.txt`
- 本机 `stackchan` profile 实时字段：`evidence/device-service-stackchan.json`
  （simulated、320×240、`audio` 相关 service feature 只有 `module-llm`，
  麦克风/扬声器能力在 Device Service 文档中以 `audio.inject` / `speaker_capture` 提供，
  但没有 ASR/LLM 后端）
- 可区分两种成因的串口行：`>>`（识别到的用户文本，`main/application.cc:663`）、
  `<<`（助手文本，`:647`）；`tts stop` 后非 manual-stop 会话回到 Listening（`:629-638`）

## 文件

- `report.md`：完整分析
- `run.json`：结构化记录
- `evidence/`：原始检索结果与代码摘录

## 未覆盖项

- 未实机运行，无法测量真实断句体验或回声影响。
- 虚拟设备未跑对话：`stackchan` profile 只能重放云端返回的内容，且需要一个绑定到作者账号的
  在线 agent；固件侧没有可复现的提示语，因此该现象无法在虚拟设备上产生或观察。
- 云端 agent 的提示词、VAD 阈值与断句参数不在任何公开仓库中，未做任何断言。
- 未确认作者固件版本、是否整包烧录、是否伴随背景音或自身 TTS 尾音。

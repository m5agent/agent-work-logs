# StackChan Issue #144：v1.6.2 英文按日语发音 — 完整分析

## 1. 问题与目标

m5stack/StackChan#144（作者 `JP1RAP`，2026-12-06T03:50:19Z，OPEN，创建时 0 评论）：

- 设备：StackChan CoreS3；
- 应用：StackChan World；
- AI Agent 模型：Qwen；
- 音色：かずね（Kazune）；
- AI Agent 启动时显示的版本：v1.6.2（此前为 v1.5.1）；
- 现象：Language 设为 Japanese 时，v1.5.1 对回复中的英文部分发音自然；升级 v1.6.2 后，
  屏幕英文文本正确，但英文听起来像日语片假名读音。把 Language 改成 English 后英文恢复自然，
  但日语又变得不自然。作者还试过 Macerio Multilingual + Qwen，重启后问题仍在。
- 作者询问：这是否是已知回归；是否有修复或能恢复旧行为的设置。

目标：只读核查 v1.6.2 固件、StackChan World App 与服务端代理中与 TTS/语言相关的路径，判断该
现象是否能归因于 v1.6.2 固件，并给出可复核的结论与仍缺的信息；不修改任何仓库、不关闭 issue。

## 2. 方法与取证环境

- 源码：只读 clone `https://github.com/m5stack/StackChan`，HEAD
  `28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400`（main，v1.6.2 合并提交，2026-11-04）。
- v1.6.2 的固件依赖由 `firmware/repos.json` 固定为上游 `78/xiaozhi-esp32 v2.5.2`
  （`49b4380`）；只读 clone 该 tag 以核对 TTS 消息处理和 hello 内容。
- 本机 Device Service：只读查询 `GET /api/v1/devices`，实时列表中存在 `stackchan`
  profile（`simulated`，ILI9342C 320×240，touch，`backend_ready=true`）。
- 语音目录接口：未认证 `GET https://xiaozhi.me/api/user/tts-list` 返回
  `401 {"success":false,"message":"No token provided"}`。没有使用、借用或保存任何账号凭据。
- 未构建、未运行 Flutter App；未连接实机；未启动虚拟设备会话；未读取 xiaozhi.me 的服务端实现。

## 3. 代码路径

### 3.1 固件只负责播放与显示，不做 TTS

v1.6.2 固定的 xiaozhi-esp32 v2.5.2 中，服务端音频包进入解码队列：

`main/application.cc:554-558`：

```cpp
protocol_->OnIncomingAudio([this](std::unique_ptr<AudioStreamPacket> packet) {
    if (GetDeviceState() == kDeviceStateSpeaking) {
        audio_service_.PushPacketToDecodeQueue(std::move(packet));
    }
});
```

`tts` 消息只切换 Speaking/Idle/Listening 状态，`sentence_start` 只把文本交给显示层：

`main/application.cc:619-661`：

```cpp
} else if (strcmp(type->valuestring, "tts") == 0) {
    ...
    if (strcmp(state->valuestring, "start") == 0) {
        ... SetDeviceState(kDeviceStateSpeaking);
    } else if (strcmp(state->valuestring, "stop") == 0) {
        ...
    } else if (strcmp(state->valuestring, "sentence_start") == 0) {
        auto text = cJSON_GetObjectItem(root, "text");
        ...
        display->SetChatMessage("assistant", message.c_str());
    }
}
```

设备 hello 只声明传输、能力和音频参数，不携带语言或音色：

`main/protocols/websocket_protocol.cc:199-222`：

```cpp
cJSON_AddStringToObject(root, "type", "hello");
...
cJSON_AddStringToObject(root, "transport", "websocket");
cJSON* audio_params = cJSON_CreateObject();
cJSON_AddStringToObject(audio_params, "format", "opus");
cJSON_AddNumberToObject(audio_params, "sample_rate", 16000);
cJSON_AddNumberToObject(audio_params, "channels", 1);
cJSON_AddNumberToObject(audio_params, "frame_duration", OPUS_FRAME_DURATION_MS);
```

因此，设备端没有把文本转成音素、选择语言或改变发音的代码路径；它只解码并播放服务端已经合成
好的 Opus 流。

### 3.2 App 把 Language 和音色作为 agent 配置提交

`app/lib/view/popup/edit_agent.dart:196-209` 构造 `AgentCreate`，其中：

```dart
ttsVoice: selectedTtsVoice.value!.voiceId!,
...
language: selectedLanguage.value,
```

`app/lib/model/XiaoZhi/agent_create.dart:58-70` 把字段序列化为 JSON：

```dart
if (ttsVoice != null) data['tts_voice'] = ttsVoice;
...
if (language != null) data['language'] = language;
```

`app/lib/util/xiao_zhi_util.dart:363-367` 提交到 agent 配置接口：

```dart
Future<bool> updateAgent(int agentId, AgentCreate agentParams) async {
  final response = await _dio.post(
    "api/agents/$agentId/config",
    data: agentParams.toJson(),
  );
```

服务端代理的 agent 配置模型同样包含这两个字段（`server/internal/model/xiaozhi/agent.go:68-82`）：

```go
TtsVoice  string `json:"tts_voice"`
...
Language  string `json:"language"`
```

### 3.3 语言列表来自远端语音目录

`app/lib/model/XiaoZhi/tts_list.dart:18-37` 把 `tts_voices` 解析为
`Map<String, List<TTsVoice>>`；`app/lib/view/popup/edit_agent.dart:85-100` 用它的 key 生成
Language 列表，并在切换 Language 时刷新该语言下的音色列表。也就是说，Language 是语音目录里的
语言 key，选中的 voice 是该 key 下的一个音色；两者一起提交给服务端。

### 3.4 v1.6.2 的改动范围

`firmware/repos.json:17-22`：

```json
{
    "url": "https://github.com/78/xiaozhi-esp32.git",
    "path": "xiaozhi-esp32",
    "branch": "v2.5.2",
    "patch": "patches/xiaozhi-esp32.patch"
}
```

v1.6.2 提交 `0808a47` 的说明是升级 ESP-IDF 6.1 与 XiaoZhi v2.5.2、改用上游音频/摄像头驱动、
调整 Wi-Fi AP 选择与 ESP-NOW 等；`firmware/patches/xiaozhi-esp32.patch` 中与
`tts`/`language` 相关的命中仅为 `Lang::Strings` 资源引用，没有 TTS 合成、语言选择或音素处理
的改动。

`firmware/sdkconfig.defaults` 在 v1.6.2 中仍为 `CONFIG_LANGUAGE_EN_US=y`，这是设备界面文案
语言，与 App 里 AI Agent 的对话语言是两条独立路径。

## 4. 对作者现象的分析

1. **作者的 A/B 测试已经把变量定位到 Language。** 同一模型、同一音色，只把 Language 从
   Japanese 改成 English，英文发音就恢复自然；这说明服务端 TTS 的发音选择随 `language` 值变化，
   而不是随固件音频路径变化。
2. **Macerio Multilingual 的结果与之相符。** 多语言音色仍受显式 Language 约束时，英文会被按
   Japanese 的发音规则处理；换音色不一定能绕过 Language 的作用。
3. **当前 App/agent 模型是“一个 agent 一个对话语言”。** App 只提交一个 `language` 字符串，
   没有逐句语言切换；XiaoZhi 的控制台指南同样是把“对话语言 + 音色”作为 agent 级设置
   （https://docs.xiaozhi.me/en/console/）。因此 Language=Japanese 时英文带日语发音、
   Language=English 时日语带英语发音，是同一套单语言配置的两端，不能同时满足。
4. **v1.5.1 与 v1.6.2 的差异不在公开固件源码里。** 固件从 v1.6.0 升级到 v1.6.2 的 diff 没有
   TTS/语言逻辑；服务端 TTS 实现不在本仓库。若 v1.5.1 时确实是同一音色、同一 Language=Japanese，
   则差异更可能发生在服务端 TTS 或 agent 配置侧，而不是设备固件。若 v1.5.1 用的不是かずね，
   则音色变化本身也足以解释听感差异。现有报告没有说明这一点，不能替作者下结论。

## 5. 结论与边界

- 不能确认这是 v1.6.2 固件回归；固件没有 TTS 合成/发音选择路径，只播放服务端音频并显示文本。
- 发音由服务端 TTS 的语言与音色决定；App 把 Language 和 voice 作为 agent 配置提交。
- 当前没有“逐句混合语言”的设置；一个 agent 只有一个对话语言。若需要日英混读，需要服务端
  支持逐句语言检测/切换，或接受单一语言下的口音取舍。
- 结论层级为 **code-level verification**；硬件与虚拟设备均 `NOT RUN`。服务端差异无法从公开
  源码确认，因此不宣称 v1.5.1 的具体行为一定由某一方改动造成。

## 6. 未覆盖项

- 硬件验证 `NOT RUN`：本机没有 CoreS3 / StackChan DUT，无法实机听取 v1.5.1 与 v1.6.2 的 TTS
  并做听感对照。
- 虚拟设备验证 `NOT RUN`：本机存在 `stackchan` profile，但它只复现设备侧固件运行时，没有绑定
  xiaozhi agent/音色，也无法判断音素；发音在云端 TTS 生成，虚拟设备不能覆盖该段。
- 服务端 TTS 内部行为 `NOT RUN`：xiaozhi.me 的 TTS 实现不在本仓库，无法确认其 `language`
  处理在 v1.5.1 → v1.6.2 之间是否变化。
- 未构建/运行 Flutter App；未读取真实语音目录（401，无账号令牌）；未取得作者的 App 版本、
  音色 ID 与 v1.5.1 对照结果。

## 7. 处理方式

只向原 issue 发布一条英文回复（跟随原帖语言），结构为结论 → 证据等级 → 代码位置 → 未覆盖项，
并请作者补充 App 版本、v1.5.1 是否同一音色、精确 Language key/voice ID 与 v1.5.1 对照结果。
不关闭 issue、不 push 代码、不修改他人仓库。

已发布回复：https://github.com/m5stack/StackChan/issues/144#issuecomment-7451132528

回复正文：

> Thanks for the detailed before/after report.
>
> **Conclusion.** I can't confirm this as a v1.6.2 firmware regression. The firmware does not
> synthesize or re-phonemize speech: it receives Opus TTS packets and pushes them to the decode
> queue, while the `tts` message only drives the speaking state and the on-screen
> `sentence_start` text (xiaozhi-esp32 v2.5.2, pinned by `firmware/repos.json`,
> `main/application.cc:554-558` and `:619-661`). The v1.6.2 diff is a XiaoZhi v2.5.2 +
> audio-driver upgrade (`m5stack/StackChan@28b9f0c8`); it adds no language or TTS logic.
>
> **Where the pronunciation is selected.** The app submits the Agent Setting Language and voice
> as the agent's `language` and `tts_voice` (`app/lib/view/popup/edit_agent.dart:203`,
> `app/lib/model/XiaoZhi/agent_create.dart:66`, `app/lib/util/xiao_zhi_util.dart:363-367`).
> The language list comes from the `tts_voices` keys of `GET /api/user/tts-list`
> (`app/lib/model/XiaoZhi/tts_list.dart:18-37`), and the server stores both fields in the agent
> config (`server/internal/model/xiaozhi/agent.go:68-82`). Your A/B test — same model and voice,
> only Language changed — isolates the effect to that `language` value, upstream of the device.
> Your Macerio Multilingual result is consistent with the explicit Language value still taking
> precedence over the voice's own multilingual behavior.
>
> **What this means for a fix.** The app has one Language value per agent and no per-sentence
> mixed-language switch; XiaoZhi's console guide likewise describes one conversation language per
> agent (https://docs.xiaozhi.me/en/console/). So with Language=Japanese the TTS is driven as
> Japanese, and English words get Japanese phonology; Language=English gives natural English but
> English-accented Japanese. A setting that gives both at once does not exist in the current
> app/agent model; that would need server-side per-sentence language detection, not a firmware
> change.
>
> **Evidence class and limits.** code-level verification. Hardware validation is NOT RUN (no
> CoreS3/StackChan DUT here). Virtual-device validation is NOT RUN because the local `stackchan`
> profile (`simulated/display`) only exercises the device-side playback path and has no bound
> XiaoZhi agent/voice, so it cannot reproduce the server-side phoneme choice; the XiaoZhi TTS
> service is not in this repository. I therefore cannot see whether the server-side language
> handling changed between v1.5.1 and v1.6.2.
>
> To pin the version difference down, could you share the StackChan World app version (not the
> firmware version), whether かずね was also the selected voice on v1.5.1, the exact Language key
> and voice ID, and — if you still have v1.5.1 — whether the same agent/voice reproduces there?
> That will distinguish a server-side/config change from a device-side change.

# 源码引用

源码：

- `m5stack/StackChan` main `28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400`（v1.6.2 合并提交）
- `78/xiaozhi-esp32` tag `v2.5.2`（`49b4380`），由 `firmware/repos.json` 固定

## 固件播放路径（xiaozhi-esp32 v2.5.2）

`main/application.cc:554-558`：

```cpp
protocol_->OnIncomingAudio([this](std::unique_ptr<AudioStreamPacket> packet) {
    if (GetDeviceState() == kDeviceStateSpeaking) {
        audio_service_.PushPacketToDecodeQueue(std::move(packet));
    }
});
```

`main/application.cc:619-661`（节选）：

```cpp
} else if (strcmp(type->valuestring, "tts") == 0) {
    auto state = cJSON_GetObjectItem(root, "state");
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

`main/protocols/websocket_protocol.cc:199-222`（节选）：

```cpp
cJSON_AddStringToObject(root, "type", "hello");
cJSON_AddNumberToObject(root, "version", version_);
...
cJSON_AddStringToObject(root, "transport", "websocket");
cJSON* audio_params = cJSON_CreateObject();
cJSON_AddStringToObject(audio_params, "format", "opus");
cJSON_AddNumberToObject(audio_params, "sample_rate", 16000);
cJSON_AddNumberToObject(audio_params, "channels", 1);
cJSON_AddNumberToObject(audio_params, "frame_duration", OPUS_FRAME_DURATION_MS);
```

结论：hello 不含语言/音色；设备不合成语音，也不改变音素。

## v1.6.2 依赖

`firmware/repos.json:17-22`：

```json
{
    "url": "https://github.com/78/xiaozhi-esp32.git",
    "path": "xiaozhi-esp32",
    "branch": "v2.5.2",
    "patch": "patches/xiaozhi-esp32.patch"
}
```

`git show --stat 0808a47`：52 个文件，+1277/−2342；说明为 ESP-IDF 6.1 + XiaoZhi v2.5.2、
上游音频/摄像头驱动、Wi-Fi AP 与 ESP-NOW 修复等。

`grep -n 'tts\|language' firmware/patches/xiaozhi-esp32.patch` 只命中
`#include "assets/lang_config.h"` 与 `Lang::Strings` 资源引用，没有 TTS 合成或语言选择改动。

`firmware/sdkconfig.defaults`：`CONFIG_LANGUAGE_EN_US=y`，属于设备界面文案语言。

## App 提交路径

`app/lib/view/popup/edit_agent.dart:196-209`：

```dart
final agentParams = AgentCreate(
  agentName: agentNameController.text.trim(),
  llmModel: selectedModel.value!.name!,
  ttsVoice: selectedTtsVoice.value!.voiceId!,
  ttsSpeechSpeed: ttsSpeed.value,
  ttsPitch: ttsPitch.value,
  asrSpeed: asrSpeed.value,
  language: selectedLanguage.value,
  ...
);
```

`app/lib/model/XiaoZhi/agent_create.dart:58-70`：

```dart
if (ttsVoice != null) data['tts_voice'] = ttsVoice;
...
if (language != null) data['language'] = language;
```

`app/lib/util/xiao_zhi_util.dart:363-367`：

```dart
Future<bool> updateAgent(int agentId, AgentCreate agentParams) async {
  final response = await _dio.post(
    "api/agents/$agentId/config",
    data: agentParams.toJson(),
  );
```

## 语言列表来源

`app/lib/model/XiaoZhi/tts_list.dart:18-37`：

```dart
final languageList = json['languages'] is List
    ? List<String>.from(json['languages'].map((x) => x.toString()))
    : <String>[];

Map<String, List<TTsVoice>>? voiceMap;
if (json['tts_voices'] != null) {
  voiceMap = {};
  final jsonMap = json['tts_voices'] as Map;
  jsonMap.forEach((key, value) {
    if (value is List) {
      voiceMap![key.toString()] = value
          .map((item) => TTsVoice.fromJson(item as Map<String, dynamic>))
          .toList();
    }
  });
}
```

`app/lib/view/popup/edit_agent.dart:85-100`：`languageList.value = ttsData!.ttsVoices!.keys.toList();`
并在切换 Language 时用 `ttsData!.ttsVoices![lang]` 刷新音色。

## 服务端 agent 配置

`server/internal/model/xiaozhi/agent.go:68-82`：

```go
type AgentConfig struct {
    AgentName           string   `json:"agent_name"`
    AssistantName       string   `json:"assistant_name"`
    LlmModel            string   `json:"llm_model"`
    TtsVoice            string   `json:"tts_voice"`
    TtsSpeechSpeed      string   `json:"tts_speech_speed"`
    TtsPitch            int      `json:"tts_pitch"`
    AsrSpeed            string   `json:"asr_speed"`
    Language            string   `json:"language"`
    ...
}
```

## 版本边界

- v1.5.1 固件源码不在公开仓库；只能比较 v1.6.0 → v1.6.2。
- xiaozhi.me 的 TTS 服务端实现不公开；无法从本仓库确认 `language` 处理是否在两个版本之间变化。

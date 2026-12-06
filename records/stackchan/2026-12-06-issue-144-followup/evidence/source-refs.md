# 源码引用（m5stack/StackChan @ 28b9f0c8, main）

## 设备侧：不参与音素选择

| 位置 | 内容 |
| --- | --- |
| `xiaozhi-esp32 v2.5.2 main/application.cc:554-558` | 入站 Opus 包直接 `PushPacketToDecodeQueue` |
| `xiaozhi-esp32 v2.5.2 main/application.cc:619-661` | `tts` 消息只切说话状态并显示 `sentence_start` 文本 |
| `xiaozhi-esp32 v2.5.2 main/protocols/websocket_protocol.cc:199-222` | `hello` 仅含 type/version/features/transport/audio_params，无 language/voice |
| `firmware/repos.json:17-22` | 固定 `xiaozhi-esp32` v2.5.2 |
| `firmware/patches/xiaozhi-esp32.patch` | 无 language/TTS 合成改动 |

## App：语言与音色的提交与回绑

```dart
// app/lib/view/popup/edit_agent.dart:129-134
// In edit mode the language must exist in the dynamic list.
if (languageList.contains(agent.language)) {
  selectedLanguage.value = agent.language!;
} else if (languageList.isNotEmpty) {
  selectedLanguage.value = languageList.first;
}
```

```dart
// app/lib/view/popup/edit_agent.dart:147-154
if (agent.ttsVoice != null) {
  Future.delayed(const Duration(milliseconds: 100), () {
    selectedTtsVoice.value = ttsList.firstWhereOrNull(
      (t) => t.voiceId == agent.ttsVoice,
    );
    update();
  });
}
```

```dart
// app/lib/view/popup/edit_agent.dart:196-203（保存时提交）
ttsVoice: selectedTtsVoice.value!.voiceId!,
language: selectedLanguage.value,
```

```dart
// app/lib/model/XiaoZhi/tts_list.dart:54-80（音色条目字段）
class TTsVoice {
  bool? top;
  String? voiceId;
  String? voiceName;
  String? language;
  String? createdAt;
  String? voiceDemo;
  ...
  voiceId: json['voice_id']?.toString(),
  voiceName: json['voice_name']?.toString(),
  language: json['language']?.toString(),
```

## 版本事实

- 仓库内 App：`app/pubspec.yaml` → `version: 1.2.8+32`，最后修改 `eff0d6b5`（2026-10-22）。
- 作者使用 App 1.2.13，未在发音变化时更新 App。
- 固件 v1.6.2：`0808a479`（2026-11-04），合并 `28b9f0c8`。
- 仓库无 GitHub Release 与 tag，公开渠道没有可直接回刷的 v1.5.1 二进制。

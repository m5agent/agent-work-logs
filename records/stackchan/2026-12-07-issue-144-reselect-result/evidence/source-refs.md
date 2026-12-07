# 源码引用（m5stack/StackChan @ 28b9f0c8, main）

## 本轮新增：保存直提上游 agent 配置

```dart
// app/lib/view/popup/edit_agent.dart:196-209（组装）
final agentParams = AgentCreate(
  agentName: agentNameController.text.trim(),
  llmModel: selectedModel.value!.name!,
  ttsVoice: selectedTtsVoice.value!.voiceId!,
  ttsSpeechSpeed: ttsSpeed.value,
  ttsPitch: ttsPitch.value,
  asrSpeed: asrSpeed.value,
  language: selectedLanguage.value,
  character: characterController.text.trim(),
  memory: memoryController.text.trim(),
  memoryType: memoryType.value,
  mcpEndpoints: selectedMcpEndpoints,
  productMcpEndpoints: [],
);
```

```dart
// app/lib/view/popup/edit_agent.dart:212-213（编辑模式）
if (isEdit.value) {
  result = await XiaoZhiUtil.shared.updateAgent(agent!.id!, agentParams);
```

```dart
// app/lib/util/xiao_zhi_util.dart:363-367
Future<bool> updateAgent(int agentId, AgentCreate agentParams) async {
  final response = await _dio.post(
    "api/agents/$agentId/config",
    data: agentParams.toJson(),
  );
```

```dart
// app/lib/model/XiaoZhi/agent_create.dart:62-66（payload 字段）
if (ttsVoice != null) data['tts_voice'] = ttsVoice;
...
if (language != null) data['language'] = language;
```

即：作者「重选并保存」后，上游 agent 配置里必然是当前目录中的日文语言键 + かずね 的 `voice_id`。

## 本轮修正：语言切换会重置音色

```dart
// app/lib/view/popup/edit_agent.dart:69
ever(selectedLanguage, (lang) => _updateTtsVoiceList(lang));
```

```dart
// app/lib/view/popup/edit_agent.dart:103-111
void _updateTtsVoiceList(String lang) {
  ...
  ttsList.value = ttsData!.ttsVoices![lang] ?? [];
  selectedTtsVoice.value = ttsList.isNotEmpty ? ttsList.first : null;
  update();
}
```

```dart
// app/lib/view/popup/edit_agent.dart:444（语言下拉选择）
model.selectedLanguage.value = model.languageList[index];
```

因此 Language 由 Japanese 改为 English 时，音色被换成 English 列表首个音色；上一轮第 3 项检查
（「同 agent 同音色把 Language 改为 English」）在 1.2.x 上实际不成立。

## 编辑页语言回落与音色回绑（复核）

```dart
// app/lib/view/popup/edit_agent.dart:130-134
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

## 固件 v1.6.2

- `git show --stat 0808a479`：52 个文件；`cores3_audio_codec.cc/.h` 删除（-246/-37），改用上游音频驱动；
  `firmware/repos.json` 将 `xiaozhi-esp32` pin 从 v2.2.4 改为 v2.5.2（相对父提交 `a324ff8`）。
- `git show 0808a479 | grep -E '^[+-].*(tts|TTS|language|Language|voice|Voice)'`：仅命中
  `CONFIG_SR_WN_WN9_HISTACKCHAN_TTS3` → `CONFIG_SR_WN_WN9L_HISTACKCHAN_TTS3`（唤醒词模型名），
  无 TTS/语言逻辑改动。

## 服务端转发（StackChan World BFF）

```go
// server/internal/xiaozhi/xiaozhi.go:718-739（UpdateAllDevices 内的转发，示例）
parameters := xiaozhi.AgentConfig{
    ...
    Language:            agent.Language,
    ...
}
```

`server/` 只做配置代理/转发与设备激活，不含 TTS 合成实现。

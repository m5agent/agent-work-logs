# StackChan Issue #144 第三轮完整报告

## 1. 背景

`m5stack/StackChan#144`「[Bug] StackChan CoreS3 v1.6.2: English is read with Japanese pronunciation」，
作者 JP1RAP。前两轮（2026-12-06）已确认：设备只把服务端下发的 Opus 音频入解码队列、按 `sentence_start`
显示文本，不参与音素/语言选择；App 把 Agent Setting 的 Language 与音色作为 `language` / `tts_voice`
提交给上游；作者的 A/B（同模型同音色只改 Language）已把变量定位到语言值。上一轮给出两个服务端候选与
5 项无需回退的检查。

本轮新增作者评论（2026-12-07T14:44:03Z）：

> The current settings are Language: Japanese and Voice: Kazune. I reselected and saved these settings,
> but the issue remains: English is still pronounced with Japanese katakana pronunciation. When I
> changed the Language setting to English, the English speech sounded natural, with native-like pronunciation.

## 2. 本轮要回答的问题

这是感谢还是需要回复？——不是纯感谢：作者报告了两项新实验结果（重选保存无效、切到 English 后英文自然），
等价于回答上一轮的第 2、3 项检查，需要据此更新结论并给出下一步。最新评论为作者本人（非组织成员），
本轮之前 m5agent 已回复两次，故需且只需一条回复。

## 3. 读取与核对

- 只读 `gh issue view`：OPEN，4 条评论，顺序为 m5agent → 作者 → m5agent → 作者；无组织成员插话。
- 浅克隆 `m5stack/StackChan` 至 `28b9f0c8`（main，v1.6.2），核对 App 保存链路与 server/ 目录。
- `git show --stat 0808a479`：v1.6.2 相对父提交 52 个文件；`git show 0808a479 | grep -E '^[+-].*(tts|TTS|language|Language|voice|Voice)'`
  只命中唤醒词模型名（`CONFIG_SR_WN_WN9_HISTACKCHAN_TTS3` → `..._WN9L_...`），无 TTS/语言逻辑改动。
- 本机 Device Service 设备列表只读查询：`stackchan` profile 存在，`esp32sim` / `m5stack-stackchan` /
  320×240 / `backend_ready`；无绑定 agent 或音色。

## 4. 结论与依据

### 4.1 「旧配置被改写」候选排除

App 编辑页保存时组装 `AgentCreate`（`app/lib/view/popup/edit_agent.dart:196-209`），其中
`ttsVoice: selectedTtsVoice.value!.voiceId!`、`language: selectedLanguage.value`；编辑模式调用
`XiaoZhiUtil.updateAgent`（`:212-213`），后者直接 `POST api/agents/{id}/config` 并带 `toJson()`
（`app/lib/util/xiao_zhi_util.dart:363-367`），序列化时写入 `tts_voice` 与 `language`
（`app/lib/model/XiaoZhi/agent_create.dart:62-66`）。因此作者重选保存后，上游 agent 配置里确实是
「当前目录中的日文语言键 + かずね 的 voice_id」。既然现象不变，片假名读音就是该合法组合当前的行为，
不是目录变更后残留的旧值。

### 4.2 上一轮第 3 项检查的设计缺陷（本轮修正）

`initPageData` 里 `ever(selectedLanguage, (lang) => _updateTtsVoiceList(lang))`
（`edit_agent.dart:69`），而 `_updateTtsVoiceList` 无条件把音色设为该语言列表第一项
（`:103-111`）；语言下拉赋值在 `:444`。所以把 Language 从 Japanese 改为 English 时，音色被同步换成
English 列表的首个音色，作者听到的自然英文来自另一个英文音色，而不是「同一 かずね 在 English 下」。
该项结果只能说明英文音色路径正常；无法区分「voice_id 背后的模型变了」与「日文 language 值开始对拉丁
文本强制日文音素」。

（顺带复核：编辑页加载时若存储语言不在目录中会静默落到目录首个语言键 `:130-134`，音色按 `voice_id`
回绑 `:147-154`；作者看到的是 Japanese 且音色解析到 かずね，说明存储值本就在当前目录内。）

### 4.3 剩余候选

1. 同一 `voice_id`（かずね）背后的合成服务/模型在两段时间之间发生变化；
2. 日文 `language` 值现在对拉丁文本强制日文音素（此前后端可能做逐段语言判定）。

两者都在上游 TTS，服务实现不在本仓库（`server/` 只是 StackChan World 的 BFF：持有并向上游
`api/agents/{id}/config` 转发 `language`/`tts_voice`，见 `server/internal/xiaozhi/xiaozhi.go:718-739`），
无法从公开源码或本地虚拟设备区分。

### 4.4 因此

- 不是 v1.6.2 固件回归（diff 无 TTS/语言逻辑；设备只解码 Opus）。
- 作者侧已没有可改的设置能恢复 v1.5.1 行为；能做的只有向上游服务方报告并索取说明。
- 该 App/agent 模型仍无逐句混语模式，过渡期只能按语言切换。

## 5. 给作者的回复结构

结论（两项结果排除了什么、修正了哪一项检查）→ 证据等级（code-level）→ 必要步骤（向服务方报告的具体
字段、可选的新 agent 对照、过渡办法）→ 未覆盖项（硬件/虚拟设备/上游 TTS 版本历史）。

已发布单条评论：https://github.com/m5stack/StackChan/issues/144#issuecomment-7485784247（issue 保持 OPEN，未关闭、未 push 上游代码）。

## 6. 未覆盖项与风险

- 无实机，无法做 v1.5.1 与 v1.6.2 的听感 A/B；无 CoreS3 DUT。
- 虚拟设备无法复现：音素在云端生成，profile 也没有绑定 agent/音色。
- 未使用账号令牌探测实时语音目录，无法确认 かずね 当前 voice_id 与 language 字段。
- App 引用基于仓库内 1.2.8+32，作者为 1.2.13。
- 未改动仓库代码、未关闭 issue、未 push 到他人仓库。

# StackChan #144 后续：同 App / 同音色 / 同语言下的英文发音差异

## 背景

- 条目：https://github.com/m5stack/StackChan/issues/144（OPEN）
- 作者：JP1RAP（非组织成员）
- 首轮（2026-12-06 03:58Z）已判定不能确认 v1.6.2 固件回归，并请作者补 App 版本、v1.5.1 所用音色、
  确切 Language key 与音色 ID，以及能否在 v1.5.1 复测。
- 第二轮（2026-12-06 15:04Z）作者补充：App 1.2.13，未在发音变化时更新 App；v1.5.1 与 v1.6.2 均使用
  同一音色 かずね；Language=Japanese 时 v1.5.1 英文自然、v1.6.2 英文呈片假名式；无法回退 v1.5.1 复测。

## 假设与结论

假设 H1：v1.6.2 固件改变了发音选择路径。

结论：H1 不成立（源码层面）。设备侧只把服务端 Opus 包送入解码队列，并显示 `sentence_start` 文本；
`hello` 只携带 `audio_params`。v1.6.2 的依赖升级到 xiaozhi-esp32 v2.5.2，补丁无 language/TTS 合成改动。
因此“仅固件变化”这一前提与现象之间需要服务端变量解释。

替代假设（未验证，二者均可解释现象）：

- H2：agent 存储的 `language` / `tts_voice` 被改写。编辑页在存储语言不在目录时静默回落到目录首个
  语言键，并按 `voice_id` 回绑音色；目录侧改名后在编辑页保存一次即可改变服务端合成参数。
- H3：名字 かずね 背后的音色解析到不同模型。语音目录由远端 `GET /api/user/tts-list` 提供，每条自带
  `voice_id` 与 `language`，显示名不构成稳定身份。

无法在公开源码内区分 H2/H3：xiaozhi.me 的 TTS 与服务端实现不在本仓库，且无账号令牌读取实时目录
（未认证探测 401）。

## 给作者的无回退检查

1. 对比日文语句的音高/语速/音色：设备音频路径变化会同时影响日文与英文。
2. 打开 agent 设置先不改动，确认 Language 仍为 Japanese、音色仍解析到 かずね；再重新选择并保存复测。
3. 同 agent 同音色把 Language 改为 English 读同一句：英文自然说明 `language` 仍在驱动合成；
   英文仍呈片假名说明音色绑定而非 `language` 值变化。
4. 新建 agent（Japanese + かずね）绑定同一设备测试：新 agent 正常则指向旧 agent 存储配置。
5. 提供最后一次在 v1.5.1 听到自然英文的日期，用于与服务端变更时间对齐。

## 执行环境

- macOS；通过 `gh api` 只读读取 `m5stack/StackChan` 仓库文件与提交历史；未 clone 到本地磁盘。
- 本机 Device Service 只读 `GET /api/v1/devices`，确认存在 `stackchan`（`simulated`、ILI9342C 320×240）。
- 未使用 xiaozhi.me 账号凭据；未构建 Flutter App；未运行固件。

## 证据

见 `evidence/source-refs.md`。所有行号基于 `m5stack/StackChan @ 28b9f0c8`（main）。

## 未覆盖项与风险

- 硬件验证 NOT RUN：无 CoreS3 / StackChan DUT。
- 虚拟设备验证 NOT RUN：`stackchan` profile 无绑定 agent/音色，无法判断云端音素。
- 服务端 TTS 行为 NOT RUN：实现不公开。
- App 1.2.13 未构建；App 侧结论基于仓库内 1.2.8+32 源码，1.2.9–1.2.13 的差异未覆盖。
- 未做听感对比；结论仅关于代码路径与配置流向，不判断实际音频质量。

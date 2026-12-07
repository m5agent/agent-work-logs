# StackChan Issue #144 第三轮：重选并保存后现象仍在

- 日期：`2026-12-07`
- 结果：`REVIEW`
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/StackChan/issues/144
- GitHub 回复：https://github.com/m5stack/StackChan/issues/144#issuecomment-7485784247
- 源码版本：`m5stack/StackChan @ 28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400`（main，v1.6.2）
- 环境：macOS；只读 clone 与源码阅读；本机 Device Service 设备列表只读查询；未使用任何 xiaozhi 账号凭据

## 结论

作者补充了两条运行时结果：`Language: Japanese` + 音色 かずね 重新选择并保存后，英文仍按片假名读音；
把 Language 改成 English 后英文自然。据此：

1. **「旧 agent 存储配置被改写」这一候选可以排除。** App 保存时直接把 `language` 与 `tts_voice`
   提交到上游 agent 配置端点（`app/lib/view/popup/edit_agent.dart:196-217` →
   `app/lib/util/xiao_zhi_util.dart:363-367`，payload 见
   `app/lib/model/XiaoZhi/agent_create.dart:62-66`），因此重选保存后服务端持有的确实是「当前语言目录里
   的日文键 + かずね 的 voice_id」这一组合；片假名读音是该组合当前产生的行为，而不是残留值。
2. **修正上一轮给作者的第 3 项检查。** 1.2.x 的语言下拉切换会把音色重置为该语言列表的第一项
   （`app/lib/view/popup/edit_agent.dart:69`、`:103-111`、`:444`）。所以「Language=English 英文自然」
   比较的是另一个英文音色，而不是「同一 かずね 音色在 English 下」；它只能说明英文音色仍正常，不能
   证明 かずね 自身未变。
3. **剩余候选都在上游**：同一 voice_id 背后的合成服务发生变化，或日文 `language` 值现在对拉丁文本强制
   日文音素；两者从仓库外部无法区分。v1.6.2 固件 diff 仍不含 TTS/语言逻辑（仅 XiaoZhi 2.2.4 → 2.5.2
   与音频/摄像头驱动替换），设备只解码服务端下发的 Opus。

结论层级为 **code-level verification**；硬件与虚拟设备均 `NOT RUN`。上游 TTS 服务及其版本历史不在
本仓库内（`server/` 只做配置代理与转发），v1.5.1 与 v1.6.2 两个时间点的服务端差异无法从公开源码确认。

## 给作者的下一步

1. 向 StackChan World / XiaoZhi 服务方报告：App 1.2.13、固件 v1.6.2（原 v1.5.1）、Language=Japanese、
   音色 かずね、重选保存结果、最后一次听到自然英文的时间；问该 voice_id 背后的日文合成是否变更，
   或 `ja` 语言标签是否开始对拉丁文本强制日文音素。
2. 若有第二个 agent 名额：新建 agent（Japanese + かずね）绑同一设备读同一句。仍是片假名 → 该组合在
   账号范围内一致（符合服务端变化）；正常 → 旧 agent 仍有编辑页看不到的字段，报告时附两个 agent ID。
3. 过渡办法：英文为主的对话用 Language=English；该 App/agent 模型仍无逐句混语模式。

## 关键证据

- 保存直提上游配置：`edit_agent.dart:196-217`、`xiao_zhi_util.dart:363-367`、`agent_create.dart:62-66`。
- 语言切换重置音色：`edit_agent.dart:69`、`:103-111`、`:444`。
- 编辑页语言回落与按 voice_id 回绑：`edit_agent.dart:130-134`、`:147-154`。
- v1.6.2 diff 无 TTS/语言改动：`0808a479`（相对父提交 52 文件，音频驱动替换 + `repos.json` pin 到 xiaozhi v2.5.2，diff 中无 tts/language 逻辑行）。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/source-refs.md`：带 commit 与行号的源码片段

## 未覆盖项

- 硬件验证 `NOT RUN`：本机无 CoreS3 / StackChan DUT。
- 虚拟设备验证 `NOT RUN`：本机 `stackchan` profile 存在（`esp32sim`、`m5stack-stackchan`、320×240），
  但音素在云端 TTS 生成，且该 profile 未绑定 agent/音色。
- 服务端 TTS 内部行为 `NOT RUN`：实现不在本仓库，实时语音目录需要账号令牌（未使用凭据）。
- App 1.2.13 未构建/运行；App 侧引用来自仓库内 1.2.8+32 源码。

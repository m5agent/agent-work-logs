# StackChan Issue #141 后续：Android App 的 Personality 与 Memory 分别对应哪个字段

- 日期：`2026-12-12`
- 结果：`REVIEW`
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/StackChan/issues/141
- GitHub 回复：https://github.com/m5stack/StackChan/issues/141#issuecomment-7642057689
- 上一条记录：`../2026-12-02-issue-141-still-there-checkin/`
- 本轮触发：作者 `slimysneeze` 于 2026-12-12T02:07:30Z 追问「Agent Settings 里只有 Personality 和
  Memory，是哪一个」，指向前一轮建议修改 Character Description
- 环境：macOS；`m5stack/StackChan @ 8d3675f`（main，2026-12-10）只读检视；本机 Device Service
  仅做 profile 能力查询，未建会话
- 实机：无 K151，`NOT RUN`
- 虚拟设备：`NOT RUN`（虚拟设备跑固件，不渲染 Android 设置页；提示语由云端生成，无法在设备侧复现）

## 结论

**Personality**。它就是上一轮说的 Character Description，绑定 agent 的自由文本 `character` 字段，
保存在 App 中即作为 `character` 提交给平台；上一轮建议写入的「不要反问还在不在」属于这个字段。

Memory 是另一组字段：短期记忆开关（`OFF` / `SHORT_TERM`）加记忆内容文本，提交为 `memory_type`
与 `memory`。它用于记忆内容，不是行为策略字段。

两轮措辞不一致的原因不是 App 功能缩水，而是 1.2.8 起设置页重构：旧页
`edit_agent.dart` 的「Character Configuration → Character Description」仍在源码树里，但
`AgentConfiguration` 已无任何调用点，Settings 的「AI Agent Config」直接打开新页
（`settings.dart:437`），新页用「Personality」作分区标题（`xiaozhi_welcome_page.dart:834`）。

## 关键证据

- Settings → AI Agent Config → `XiaoZhiWelcomePage`：`app/lib/view/home/settings.dart:428-437`。
- Personality 分区内单个文本框绑定 `characterController`，占位符 `Set agent character`：
  `app/lib/view/popup/xiaozhi_welcome_page.dart:833-846`。
- 保存时 `character: characterController.text.trim()`，映射为 payload 的 `character`：
  `xiaozhi_welcome_page.dart:406`、`app/lib/model/XiaoZhi/agent_create.dart:67`。
- Memory 分区为 `Status` 选择器 + `Set memory content` 文本框，提交 `memory_type` / `memory`：
  `xiaozhi_welcome_page.dart:879-925`、`:407-408`、`agent_create.dart:68-69`。
- 旧页与不可达性：`app/lib/view/popup/edit_agent.dart:359-367`；
  `AgentConfiguration(` 全仓库只命中它自己的构造函数声明，`EditAgent(` 只在
  `agent_configuration.dart:188` 出现，故该路径已死。
- 文件历史：`xiaozhi_welcome_page.dart` 由 `eff0d6b5`（2026-10-22，「prepare 1.2.8 release for
  open source」）引入，即该措辞最早随 1.2.8 发布。

## 回复要点

1. Personality 即上一轮的 Character Description；Memory 是记忆状态与记忆内容，不用于行为策略。
2. 给出可粘进 Personality 的短指令，并说明它改变措辞、改不了服务端断句时序（与前一轮结论一致）。
3. 提示新版 Personality 输入框不再显示 2000 字上限提示，客户端未做长度校验，建议保持简短。
4. 仍未实机、未虚拟设备验证；平台如何拼装 `character`/`memory` 不在公开仓库，不做断言。

## 文件

- `report.md`：完整分析、字段映射、不可达旧页的判断过程
- `run.json`：结构化记录
- `evidence/01-issue-thread.txt`：原帖正文与全部评论（含 2026-12-12 新评论）
- `evidence/02-app-sections.txt`：设置入口、两个分区、提交 payload、旧页与可达性 grep、文件历史
- `evidence/03-device-service-stackchan.json`：本机 `stackchan` profile 脱敏摘录（已去除 device codes）
- `evidence/04-reply.md`：GitHub 回复原文

## 未覆盖项

- 实机 `NOT RUN`：无 K151，未验证指令写入 Personality 后是否真的抑制反问。
- 虚拟设备 `NOT RUN` 且不可表达：`stackchan` profile 跑固件，不渲染 Android 设置页。
- 平台侧提示词拼装不在公开仓库：`character` 与 `memory` 如何注入、`memory_type=OFF` 时文本是否
  被忽略，均未确认。
- 未取得作者 App 版本号；仅由「界面出现 Personality/Memory」与 1.2.8 源码一致推断。

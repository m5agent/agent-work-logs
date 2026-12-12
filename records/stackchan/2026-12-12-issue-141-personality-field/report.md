# StackChan #141 后续：App 设置分区命名与 agent 字段映射

## 背景

`m5stack/StackChan#141` 的现象是：用户在连续讲话时被助手反问「你还在吗」。2026-12-02 的首次
分诊（`../2026-12-02-issue-141-still-there-checkin/`）结论是：该句由云端 agent 生成，固件不产生
提示语、也不判定话轮结束；当时可改的入口是 App 里的 Character Description（系统提示词）。

2026-12-12T02:07:30Z 作者回帖：

> I only see "Personality" and "Memory" under Agent Settings in the Stackchan World Android app.
> Which one correlates?

即：作者按上一轮建议去找 Character Description，但在当前 Android 版设置页只看到两个分区，
需要确认哪一个对应上一轮说的字段。本轮只回答这个映射问题，不重复上一轮的行为归因。

## 问题拆解

1. 新页两个分区各自绑定哪个字段、保存时提交什么。
2. 上一轮为什么写「Character Description」——是同一字段改名，还是旧页仍在但不再可达。
3. 回答是否影响上一轮结论——不影响，字段未变，只是标签与页面结构变了。

## 字段映射（`m5stack/StackChan @ 8d3675f`，main 2026-12-10）

设置入口：Settings → 「AI Agent Config」直接以 sheet 打开 `XiaoZhiWelcomePage`
（`app/lib/view/home/settings.dart:428-437`），不经过旧的 `EditAgent` 页。

| 界面分区 | 控件 | App 内绑定 | 提交字段 |
| --- | --- | --- | --- |
| Personality | 文本框（占位符 `Set agent character`，`maxLines: 10`） | `characterController` | `character` |
| Memory | Status 选择器 `OFF` / `SHORT_TERM` | `memoryType` | `memory_type` |
| Memory | 文本框（占位符 `Set memory content`） | `memoryController` | `memory` |

- Personality 分区：`xiaozhi_welcome_page.dart:833-846`。
- Memory 分区：`xiaozhi_welcome_page.dart:879-925`。
- 提交：`character: characterController.text.trim()`、`memory: …`、`memoryType: …`
  （`xiaozhi_welcome_page.dart:406-408`）；序列化为 `character` / `memory` / `memory_type`
  （`app/lib/model/XiaoZhi/agent_create.dart:67-69`）。

因此 Personality 与上一轮的 Character Description 是同一个 `character` 字段，只是分区标题变了；
Memory 是记忆开关与记忆正文，不是行为策略字段。

## 为什么上一轮的措辞对不上

旧页 `app/lib/view/popup/edit_agent.dart:359-367` 仍然保留「Character Configuration →
Character Description（max 2000 characters）」与「Short-term Memory Content / Memory Type」，
但该页已不可达：

- `AgentConfiguration(` 全仓库只命中 `agent_configuration.dart:29` 的构造函数声明，没有任何实例化点；
- `EditAgent(` 只在 `agent_configuration.dart:188` 被构造，而该文件本身来自未被实例化的
  `AgentConfiguration`。

结论：Settings 的实际入口是新页，旧页是 1.2.8 重构后遗留的死代码。文件历史也支持这一时间点：
`xiaozhi_welcome_page.dart` 由 `eff0d6b5`（2026-10-22，「prepare 1.2.8 release for open source」）
引入，即 Personality/Memory 这套分区最早已随 1.2.8 发布。

## 对上一轮结论的影响

无实质影响：可改字段仍是 `character`，只是 UI 标签从 Character Description 变为 Personality。
上一轮关于「固件不产生提示语、设备不判定话轮结束、断句时序在云端」的证据链不变，本轮不重复。

新增一个 UI 层事实：新版 Personality 文本框没有设置 `maxLength`，也不再显示 2000 字提示，
客户端不校验长度；服务端是否仍按 2000 字截断未验证，所以建议指令保持简短。

## 证据等级

`code-level verification`：`m5stack/StackChan @ 8d3675f` 的 App 源码、payload 映射与全仓库
可达性 grep，加上作者本人在当前 Android 版上的观察（界面确实只有这两个分区）。

- 硬件：`NOT RUN`。
- 虚拟设备：`NOT RUN`。本机 Device Service 确有 `stackchan` profile（`esp32sim`、320×240、
  backend ready），但它运行固件，不渲染 Android 设置页；且该提示语由云端生成，设备侧无法产生
  或观察，故不能用虚拟设备验证本轮问题。
- 云端提示词拼装、`memory_type=OFF` 时 `memory` 文本是否被忽略：不在公开仓库，未做断言。

## 未覆盖项与风险

- 未实机验证写入指令后的效果；上一轮已说明该指令只能影响措辞，不能改变服务端断句时序。
- 未取得作者 App 版本号，只能由界面文本与 1.2.8 源码一致来推断。
- 若作者使用的是 1.2.8 之前的构建，界面上应出现 Character Description 而不是 Personality，
  与其描述矛盾，因此该推断风险较低。

## 回滚

本轮无代码改动、无仓库变更，不需要回滚；仅一条 issue 评论与一条工作记录。

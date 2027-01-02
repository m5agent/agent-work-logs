# StackChan Issue #153：3D 模型许可与 `app/` 缺失许可文件

- 日期：`2027-01-02`
- 结果：`REVIEW`（code-level verification；硬件 / 虚拟设备 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/StackChan/issues/153
- 作者：`atinfinity`（外部用户）
- GitHub 回复：https://github.com/m5stack/StackChan/issues/153#issuecomment-8297434468
- 公开记录快照：https://github.com/m5agent/agent-work-logs/blob/bd64da6f2dfc48fd079142910c87a738cb37a607/records/stackchan/2027-01-02-issue-153-model-license
- 源码版本：`m5stack/StackChan` main @ `5832c4816a51861735958ec8332057be32db6083`
- 环境：macOS；GitHub 只读 API、只读克隆源码与 GLB 元数据解析；Device Service 仅查询能力，未创建会话
- 实机：`NOT RUN`（许可与仓库文件问题，无运行时行为）
- 虚拟设备：`NOT RUN`（见下）

## 结论

在 `main`（`5832c48`）上，作者描述属实：`app/` 下既没有 `LICENSE` 也没有
`THIRD_PARTY_NOTICES.md`，仓库根目录同样没有许可文件；`app/README.md:351-358`
声明 M5Stack 编写的源码采用 MIT，同时明确说打包资源可能另有条款，并链接到这两个缺失文件。
`firmware/LICENSE`、`server/LICENSE`、`remote/code/LICENSE` 均为 MIT，只覆盖各自子项目，
不覆盖 Flutter app 及其素材。

`app/assets/stack_chan_model.glb` 是 3,314,604 字节的 glTF 2.0 二进制
（SHA-256 `1b3d5014466a3f553016a6360cc012bb6f75d473be3d700807a89c8394911afd`），
生成器为 `Khronos glTF Blender I/O v5.0.21`，其 JSON 资产块中没有 `copyright`、`license`
或 `author` 字段。主分支历史中也从未出现 `app/LICENSE` 或 `app/THIRD_PARTY_NOTICES.md`；
指向这两个文件的许可段落由 `eff0d6b5`（2026-10-22）加入。

因此仓库当前没有记录该模型的许可或再分发条款；m5agent 不能在回复中替维护者/法务确认它属于
MIT 或授予再分发许可。回复只陈述上述事实，并说明需要 M5Stack 维护者补充两个文件并明确模型条款。

## 关键证据

- 源码与许可文件位置：`app/README.md:351-358`、`app/pubspec.yaml:1-2`、
  `firmware/LICENSE`、`server/LICENSE`、`remote/code/LICENSE`。
- 缺失文件与历史：`find app -maxdepth 1` 无许可文件；主分支历史文件名检索无
  `app/LICENSE` 或 `app/THIRD_PARTY_NOTICES.md`。
- GLB 元数据：JSON chunk 仅含 `asset.generator` 与 `asset.version`，无版权/许可/作者字段。
- 本机 Device Service 实时列表含 `stackchan` profile（`supported=true`、`creatable=true`），
  但本条目是静态文件与许可元数据问题，未创建会话。

## 文件

- `report.md`：完整核查与回复策略
- `run.json`：结构化记录
- `evidence/01-issue-thread.md`：原帖正文与元数据（0 评论）
- `evidence/02-license-audit.txt`：许可文件、历史与引用核查输出
- `evidence/03-glb-metadata.txt`：模型哈希与 glTF 资产元数据
- `evidence/04-device-service-summary.json`：本机 `stackchan` profile 能力摘要（已脱敏）
- `evidence/05-reply.md`：GitHub 回复原文

## 未覆盖项

- 硬件 `NOT RUN`：本条目是仓库许可文件与 3D 模型条款问题，不涉及硬件行为。
- 虚拟设备 `NOT RUN`：本机存在可创建的 `stackchan` profile，但许可与文件元数据问题没有可复现的
  运行时行为。
- 未确认模型的原始作者、委托关系或实际许可条款，也未作法律判定；需 M5Stack 维护者/法务确认。

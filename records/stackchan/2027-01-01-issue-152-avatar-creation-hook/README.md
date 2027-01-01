# StackChan Issue #152：AI.Agent 自定义 Avatar 创建钩子的可行性核查

- 日期：`2027-01-01`
- 结果：`REVIEW`（code-level verification；硬件 / 虚拟设备 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/StackChan/issues/152
- 作者：`dalaofei1154`（外部用户）
- GitHub 回复：https://github.com/m5stack/StackChan/issues/152#issuecomment-8281657015
- 公开记录快照：https://github.com/m5agent/agent-work-logs/blob/0df531e77dfa82bb349abe4b76b8e7557533d646/records/stackchan/2027-01-01-issue-152-avatar-creation-hook
- 源码版本：`m5stack/StackChan` main @ `5832c4816a51861735958ec8332057be32db6083`
- 相关 PR 对照：https://github.com/m5stack/StackChan/pull/87（CLOSED，未合并，head `0127f44eda92a643c6d637e0dcb792262c1c7a0a`）
- 环境：macOS；GitHub 只读 API 与本机浅克隆源码对照；Device Service 仅查询 `stackchan` profile 能力
- 实机：无 StackChan K151，`NOT RUN`
- 虚拟设备：`NOT RUN`（见下）

## 结论

当前 `main`（`5832c48`）没有自定义 Avatar 的创建扩展点，也没有公开 PR 正在添加。
`StackChanAvatarDisplay::SetupUI()` 在同一段代码里直接构造 `DefaultAvatar`、调用
`init(lv_screen_active())`、绑定点击对话回调、`attachAvatar()` 并添加 AI.Agent 的四个
modifier，因此 GOB52、PokeChan 等自定义固件都只能替换这段实现。仓库中没有
`create_avatar` / `avatar_factory` / Avatar Kconfig 选项。

作者提议的“仅初始创建”范围与现有代码结构吻合：`avatar::Avatar` 基类本身没有
`init()` 或 `getPanel()` 虚函数（这两个方法在 `DefaultAvatar` 上），因此由可选 provider
返回已初始化的 `Avatar` 及其点击面板，`SetupUI()` 保留现有 `is_xiaozhi_ready()` 检查、
2 秒防抖点击处理、modifier 组装，并在 provider 缺失或返回空时回退 `DefaultAvatar`，
是改侵入性最小的接缝。历史上唯一相关原型是已关闭未合并的 PR #87（在其分支中引入了
`avatar::create_avatar(GetHAL().getAvatarConfig().skin)` 与 `inefa` skin）。

是否提供该 API 及具体签名属于维护者设计决策，本记录只给出代码级事实与最小接缝。

## 关键证据

- `firmware/main/hal/board/stackchan_display.cc:233-286`（`SetupUI()`）：
  `DefaultAvatar` 构造并初始化于 `:254-255`；点击处理在 `:256-267`；
  `attachAvatar` 与 `BreathModifier` / `BlinkModifier` / `HeadPetModifier` /
  `ImuEventModifier` 在 `:269-273`；已有 `hasAvatar()` 保护在 `:245-248`。
- `StackChan::attachAvatar()` 为公开方法（`firmware/main/stackchan/stackchan.h:45-48`），
  但调用者正是 `SetupUI()`，自定义 Avatar 无法仅靠它接入 AI.Agent 创建流程。
- `avatar::Avatar` 接口见 `firmware/main/stackchan/avatar/avatar/avatar.h:17-120`；
  `DefaultAvatar::init()` / `getPanel()` 见 `firmware/main/stackchan/avatar/skins/default/default.h:24-25`；
  `firmware/main/stackchan/avatar/skins/` 下仅有 `default` 一个 skin。
- `firmware/main` 中无 `create_avatar` / `avatar_factory` / `getAvatarConfig` 命中；
  `firmware/main/Kconfig.projbuild` 与 `firmware/main/CMakeLists.txt` 无 avatar 相关选项。
- PR #87（标题 “Wake word changes and adding Ineffa face.”）为 CLOSED 未合并，变更
  `stackchan_display.cc` 为 `avatar::create_avatar(GetHAL().getAvatarConfig().skin)`，
  并含 `avatar_factory.*` 与 `skins/inefa/*`；这些均不在当前 `main`。
- 本机 Device Service 实时列表含 `stackchan` profile（`esp32sim`、`m5stack-stackchan`、
  320×240、display/touch 等能力，`supported=true`、`creatable=true`）。

## 文件

- `report.md`：完整核查与回复策略
- `run.json`：结构化记录
- `evidence/01-issue-thread.md`：原帖正文与元数据（0 评论）
- `evidence/02-main-code-locations.txt`：当前 main 代码位置与检索结果
- `evidence/03-pr87-summary.txt`：PR #87 状态与相关 diff
- `evidence/04-device-service-summary.json`：本机 `stackchan` profile 能力摘要（已脱敏）
- `evidence/05-reply.md`：GitHub 回复原文

## 未覆盖项

- 硬件 `NOT RUN`：本机无 StackChan K151；本条目是源码 API/扩展点问题，不是运行时缺陷。
- 虚拟设备 `NOT RUN`：本机 `stackchan` profile 存在且可创建，但提议的钩子尚不存在，
  没有可构建或运行的实现；要验证需先有原型 PR 的固件构建。
- 维护者路线图与是否接受该 API 无法从仓库确认；需维护者确认设计方向。

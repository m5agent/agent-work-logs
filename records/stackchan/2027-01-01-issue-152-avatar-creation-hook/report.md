# 完整报告：StackChan #152

## 背景

外部用户 `dalaofei1154` 在 https://github.com/m5stack/StackChan/issues/152 询问：
他们在 StackChan K151 的 AI.Agent 上实现了自定义脸，需要改
`firmware/main/hal/board/stackchan_display.cc` 中紧邻点击对话处理的创建步骤；
GOB52 与 PokeChan 也改了同一处，并参考了 PR #87 的做法。他们希望提供一个只覆盖
初始创建的小 PR，让自定义固件提供已初始化的 Avatar 及其点击面板，同时保留 AI.Agent
现有点击处理与 modifier，并在缺省或结果不完整时回退 `DefaultAvatar`；询问是否可行
以及是否存在或计划中的扩展点。

条目状态：OPEN，0 条评论，作者为外部用户，无 m5agent 或组织成员回复，因此需要回复。
书写语言为英文，回复使用英文。

## 代码核查

基线：`m5stack/StackChan` main `5832c4816a51861735958ec8332057be32db6083`
（与作者引用的 permalink 提交一致）。

1. `StackChanAvatarDisplay::SetupUI()`（`firmware/main/hal/board/stackchan_display.cc:233-286`）
   - `:236-241` 防止重复调用；`:245-248` 若已 attach Avatar 则直接返回。
   - `:254-255` 写死 `std::make_unique<DefaultAvatar>()` 并调用 `init(lv_screen_active())`。
   - `:256-267` 将 `DefaultAvatar::getPanel()->onClick()` 连接到点击对话切换：
     先用 `GetHAL().millis()` 做 2 秒防抖，再检查 `hal_bridge::is_xiaozhi_ready()` 后
     调用 `hal_bridge::toggle_xiaozhi_chat_state()`。
   - `:269` `stackchan.attachAvatar(std::move(avatar))`；
     `:270-273` 添加 `BreathModifier`、`BlinkModifier`、`HeadPetModifier`、`ImuEventModifier`。
   - `:275-283` preview 图层、读取 `idleRandomMovementLevel`。
2. `StackChan::attachAvatar()`（`firmware/main/stackchan/stackchan.h:45-48`）是公开方法，
   但由 `SetupUI()` 自己调用；仅暴露它不足以让自定义构建在 AI.Agent 启动时注入 Avatar。
3. `avatar::Avatar`（`firmware/main/stackchan/avatar/avatar/avatar.h:17-120`）定义更新、
   表情、关键元素（左右眼、嘴、气泡）和 decorator 池等基础能力，但没有 `init()` 或
   `getPanel()` 虚函数；这两个方法定义在 `DefaultAvatar` 上
   （`firmware/main/stackchan/avatar/skins/default/default.h:24-25`）。
4. `firmware/main/stackchan/avatar/skins/` 下只有 `default` 一个 skin。
5. 全仓 `firmware/main` 检索无 `create_avatar`、`avatar_factory`、`getAvatarConfig`、
   `AvatarConfig` 命中；`firmware/main/Kconfig.projbuild` 与 `firmware/main/CMakeLists.txt`
   无任何 avatar 配置项；未发现 weak symbol 或工厂注入点。
6. PR #87（https://github.com/m5stack/StackChan/pull/87，标题 “Wake word changes and adding
   Ineffa face.”）为 CLOSED、未合并（关闭时间 2026-06-08T02:21:10Z），大小 233 文件
   +24510/-2029。其文件列表包含 `avatar_factory.cpp/.h` 与 `skins/inefa/*`，并在
   `stackchan_display.cc` 中以 `avatar::create_avatar(GetHAL().getAvatarConfig().skin)`
   替换 `DefaultAvatar` 构造。该实现只在已关闭的 PR 分支中，当前 `main` 没有任何对应符号。
7. 当前无 open PR；`gh search prs` 与 `gh pr list --state open` 未发现 avatar 钩子相关提案。

## 最小接缝分析

作者提出的范围与现有接口一致：

- provider 返回已初始化的 `Avatar` 及点击面板，避免要求 `Avatar` 基类新增 `init()`
  或 `getPanel()` 虚函数，也不需要改动现有 `SetEmotion`/`SetChatMessage`/`SetStatus`
  等通过 `stackchan.avatar()` 操作 Avatar 的路径。
- `SetupUI()` 继续负责点击面板连接（2 秒防抖 + `is_xiaozhi_ready()` +
  `toggle_xiaozhi_chat_state()`）、四个 modifier、preview 图层与 idle 配置读取。
- provider 未配置、返回空或不完整时回退 `DefaultAvatar`，与现有 `hasAvatar()` 保护一致。
- 是否采用该 API、放在 HAL 还是 `stackchan::avatar` 命名空间、如何配置选择，属于维护者
  设计决策；仓库内唯一先例是 PR #87 的 `create_avatar(skin)` 工厂（未合并）。

## 证据等级与限制

- 证据等级：`code-level verification`（当前 main 固定 commit 的源码与 PR #87 元数据/diff 核查）。
- 硬件 `NOT RUN`：无 StackChan K151；本条目为 API 设计询问而非运行时缺陷。
- 虚拟设备 `NOT RUN`：本机 Device Service 实时列表存在可创建的 `stackchan` profile
  （`esp32sim`、320×240、display/touch 等），但提议的钩子在当前固件中不存在，
  没有实现可供构建与运行；需先有原型 PR 才能构建测试镜像。
- 未确认维护者路线图或是否接受该贡献方向；回复中仅陈述源码事实并建议向维护者确认 API。
- 未修改任何仓库，未 push 上游，未关闭 issue；只计划发布一条英文回复。

## 回复策略

英文、结构为 结论 → 证据等级 → 代码位置 → 未覆盖项，引用公开工作记录固定提交链接；
明确说明无现有扩展点、PR #87 未合并、`Avatar` 基类无 `init/getPanel`，以及虚拟/硬件
验证均未执行的理由。

# StackChan Issue #150 分析报告

## 1. 问题来源与现象

- 仓库与条目：`m5stack/StackChan#150`，标题
  `[Bug] K151 v1.18.0: Second wake word detected in state: 3 (idle) but never transitions to connecting`
- 链接：https://github.com/m5stack/StackChan/issues/150
- 作者：`maxkim19931209-sudo`（外部用户，`NONE`）；状态 `OPEN`，0 条评论
- 报告环境：Device StackChan K151；Firmware `v1.18.0`（自建 `xiaozhi-esp32-server`）；
  唤醒词 `你好小智`
- 现象：第一次唤醒正常，会话干净结束；第二次唤醒串口能打印唤醒日志，但状态机不再从
  `idle`（state 3）进入 `connecting`；点屏幕仍有效。
- 报告日志：
  ```text
  Wake word detected (state: 3) -> idle -> connecting -> listening -> speaking -> idle
  Wake word detected (state: 3) -> no state transition
  ```

## 2. 版本归属

`m5stack/StackChan` 官方固件当前版本为 `1.6.2`
（`firmware/CMakeLists.txt:10`，main `1f49cfe8a7e77130f996eaeeeef251fe644f9d7e`），
并固定依赖 `78/xiaozhi-esp32` `v2.5.2`
（`firmware/repos.json:18-21`）。官方仓库不存在 `v1.18.0`。

日志格式与 `v1.18.0` 版本号对应第三方固件 `kisaragi-mochi/stackchan-mcp`
的 `firmware-v1.18.0` 标签（`4d5a1b6d3dd7af3bff2b45f4429b0802caf712a3`）。该仓库 README 说明
`firmware/` 是 `78/xiaozhi-esp32` 的 git subtree（经 `kisaragi-mochi/xiaozhi-esp32` fork），
`CHANGELOG.md:17-18` 写明当前上游 xiaozhi-esp32 版本为 `v2.2.6`，`firmware-v1.18.0`
发布于 2026-10-23。

## 3. 根因

问题在 xiaozhi-esp32 `v2.2.6` 的唤醒事件状态机：

1. 第二次唤醒时，设备状态是 `kDeviceStateIdle`（state 3），但上一轮 WebSocket 连接仍然打开，
   `protocol_->IsAudioChannelOpened()` 返回真。
2. `Application::HandleWakeWordDetectedEvent()` 的 `idle` 分支只在通道**未打开**时执行
   `SetDeviceState(kDeviceStateConnecting)`；通道已打开时直接调用
   `ContinueWakeWordInvoke()`（`stackchan-mcp` 问题固件
   `firmware/main/application.cc:951-966`；上游 `v2.2.6` `main/application.cc:785-799`）。
3. `ContinueWakeWordInvoke()` 入口检查 `GetDeviceState() != kDeviceStateConnecting`，
   条件成立就直接返回（问题固件 `:989-994`；上游 `v2.2.6` `:822-826`）。由于状态仍是
   `idle`，唤醒调用被静默丢弃，串口只有 `Wake word detected (state: 3)`，没有任何状态迁移。
4. 第一次唤醒时 WebSocket 尚未打开，因此走 `SetDeviceState(kDeviceStateConnecting)` 分支，
   能正常进入 `connecting -> listening -> speaking -> idle`。
5. 点屏幕走 `HandleStartListeningEvent()` / `HandleToggleChatEvent()` 等另一条路径，通道已打开时
   直接 `SetListeningMode()`，所以仍可工作，与报告现象一致。

## 4. 上游修复与官方固件对照

- `78/xiaozhi-esp32 v2.4.0` 的 `main/application.cc:845-867` 新增
  `BeginWakeWordInvoke()`，先执行 `SetDeviceState(kDeviceStateConnecting)`，再根据通道是否已打开
  决定直接继续或调度 `ContinueWakeWordInvoke()`。源码注释明确说明：
  “Always pass through the connecting state, even if the audio channel is already opened.
  ContinueWakeWordInvoke() rejects any other state, so skipping this transition would silently
  drop the wake word invocation.”
- `v2.5.2` 同样保留 `BeginWakeWordInvoke()`（`main/application.cc:934-975`）。
- `m5stack/StackChan` 官方 `v1.6.2` 固定 `v2.5.2`；`firmware/patches/xiaozhi-esp32.patch`
  仅在 `ContinueOpenAudioChannel()` / `ContinueWakeWordInvoke()` 处增加低功耗恢复等改动，
  未移除 `BeginWakeWordInvoke()` 的 `connecting` 迁移，因此官方固件不受该缺陷影响。
- 对报告固件的修复建议：升级到包含 xiaozhi-esp32 `>= v2.4.0` 的构建，或在
  `HandleWakeWordDetectedEvent()` 的 `idle` 分支无条件先迁移到 `connecting` 再继续；
  该修复应随 `kisaragi-mochi/stackchan-mcp` 发布。

## 5. 执行与证据

| 检查 | 方法 | 结果 |
| --- | --- | --- |
| 条目状态与回复 | `gh api repos/m5stack/StackChan/issues/150` | `OPEN`，0 评论，外部作者，无 m5agent/组织回复，需回复 |
| 问题固件版本归属 | `gh api repos/kisaragi-mochi/stackchan-mcp/git/refs/tags`、浅克隆标签 `firmware-v1.18.0` | 标签存在，HEAD `4d5a1b6...`，`CHANGELOG.md` 上游 `v2.2.6` |
| 问题代码路径 | 读取 `firmware/main/application.cc:936-994` | 已确认 open-channel 直接调用 + `ContinueWakeWordInvoke` 拒绝非 `connecting` |
| 上游行为对照 | raw 读取 `78/xiaozhi-esp32` `v2.2.6` / `v2.4.0` / `v2.5.2` | `v2.2.6` 有缺陷；`v2.4.0`、`v2.5.2` 已通过 `BeginWakeWordInvoke` 修复 |
| 官方固件对照 | `m5stack/StackChan` main `1f49cfe` 的 `CMakeLists.txt`、`repos.json`、patch | 官方 `1.6.2` 固定 `v2.5.2`，包含修复 |
| 本机虚拟设备能力 | 本机 Device Service `GET /api/v1/devices` 的 `stackchan` 条目 | profile 存在，但无唤醒词引擎/自建 xiaozhi 会话夹具 |
| 硬件复现 | 未尝试 | `NOT RUN`（无 K151 + 自建服务） |
| 虚拟设备复现 | 未建会话 | `NOT RUN`（见下） |

## 6. 未覆盖项与边界

- 硬件校验 `NOT RUN`：无 StackChan K151 实机与作者自建的 `xiaozhi-esp32-server`，未复现二次唤醒。
- 虚拟设备校验 `NOT RUN`：本机 `stackchan` profile（esp32sim，320×240，touch/network/state/
  `atom-stackchan-microphone-load`）没有唤醒词引擎，也没有自建 xiaozhi WebSocket 服务端会话夹具，
  无法驱动“首次会话结束 → WebSocket 保持连接 → 第二次麦克风唤醒”的完整路径；且被测构建是第三方
  `stackchan-mcp` `v1.18.0`，不在官方仓库。
- 未确认作者固件的具体构建来源是否确为 `stackchan-mcp`；回复中说明该版本/日志与该固件匹配，
  并请作者确认构建来源，如为其他构建则索取仓库与 commit。
- 未复现完整服务端交互；结论基于设备侧状态迁移源码与上游版本对照，与服务端实现无关。
- 未修改第三方固件或创建上游 PR。

## 7. 回复策略

- 使用英文、单条回复；结构为结论 → 证据等级 → 代码位置与修复 → 未覆盖项。
- 明确说明 `v1.18.0` 对应第三方 `stackchan-mcp` 固件（上游 xiaozhi `v2.2.6`），
  官方 `m5stack/StackChan v1.6.2` 已带 `v2.5.2` 修复。
- 给出可执行修复建议：升级到 xiaozhi-esp32 `>= v2.4.0` 的固件，或向
  `kisaragi-mochi/stackchan-mcp` 报告/请求修复。
- 标注 `code-level verification`；`Hardware validation: NOT RUN`；
  `Virtual-device validation: NOT RUN` 并解释原因；附公开记录 permalink。
- 已发布唯一一条英文回复：https://github.com/m5stack/StackChan/issues/150#issuecomment-7911204921
- 公开记录快照：`a8bf435f1ca2235d4d96d1b85941212ce2add0e4`

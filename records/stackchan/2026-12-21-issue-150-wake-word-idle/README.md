# StackChan Issue #150：第二次唤醒词在 idle 状态被丢弃

- 日期：`2026-12-21`
- 结果：`REVIEW`（code-level verification；硬件 / 虚拟设备 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/StackChan/issues/150
- 作者：`maxkim19931209-sudo`（外部用户）
- GitHub 回复：https://github.com/m5stack/StackChan/issues/150#issuecomment-7911204921
- 公开记录快照：https://github.com/m5agent/agent-work-logs/tree/a8bf435f1ca2235d4d96d1b85941212ce2add0e4/records/stackchan/2026-12-21-issue-150-wake-word-idle
- 相关固件：`kisaragi-mochi/stackchan-mcp` `firmware-v1.18.0`
  @ `4d5a1b6d3dd7af3bff2b45f4429b0802caf712a3`（其 CHANGELOG 记录上游为 xiaozhi-esp32 `v2.2.6`）
- 官方固件对照：`m5stack/StackChan` main @ `1f49cfe8a7e77130f996eaeeeef251fe644f9d7e`，
  `PROJECT_VER "1.6.2"`，`firmware/repos.json` 固定 xiaozhi-esp32 `v2.5.2`
- 环境：macOS；GitHub 只读 API / raw 文件对照；本机 Device Service `stackchan` profile 仅做能力查询，未建会话
- 实机：无 StackChan K151 + 自建 xiaozhi-esp32-server，`NOT RUN`
- 虚拟设备：`NOT RUN`（见下）

## 结论

报告中的 `v1.18.0` 与 `Wake word detected (state: 3)` 日志对应
`kisaragi-mochi/stackchan-mcp` `firmware-v1.18.0`（上游 xiaozhi-esp32 `v2.2.6`），
不是当前 `m5stack/StackChan` 官方固件（`v1.6.2`，上游 `v2.5.2`）。

根因是 xiaozhi-esp32 `v2.2.6` 的唤醒状态机缺陷：第一次会话结束后设备回到 `idle`（state 3），
但 WebSocket 仍保持连接。第二次唤醒进入 `HandleWakeWordDetectedEvent()` 的
“channel already opened” 分支，**没有先把状态切到 `connecting`** 就直接调用
`ContinueWakeWordInvoke()`；而后者在入口处要求状态必须是 `connecting`，否则立即返回。
于是串口只打印 `Wake word detected (state: 3)`，状态机不迁移，也不发起新一轮会话。
第一次唤醒时连接尚未打开，代码会正常 `SetDeviceState(kDeviceStateConnecting)`，所以第一次成功；
点屏幕走另一个处理路径（直接设置 listening/connecting），所以仍可用。

上游已在 `xiaozhi-esp32 v2.4.0` 起引入 `BeginWakeWordInvoke()` 修复：无条件先
`SetDeviceState(kDeviceStateConnecting)`，源码注释明确说明了“跳过 connecting 会静默丢弃唤醒”。
`v2.5.2` 同样包含该修复。官方 `m5stack/StackChan` 固件当前固定 `v2.5.2`，不受此缺陷影响。
修复方式是升级到包含 xiaozhi-esp32 `>= v2.4.0` 的固件，或在 `HandleWakeWordDetectedEvent()`
中先切到 `connecting` 再调用 `ContinueWakeWordInvoke()`；该 build 的修复应提交给
`kisaragi-mochi/stackchan-mcp`。

## 关键证据

- 问题固件代码：`firmware/main/application.cc:951-966` 在 `IsAudioChannelOpened()` 为真时直接调用
  `ContinueWakeWordInvoke()`，状态仍为 `idle`；`:989-994` 在状态不是 `connecting` 时直接返回。
- 上游 `v2.2.6` 同样逻辑：`main/application.cc:785-799`、`:822-826`。
- 上游修复：`v2.4.0` `main/application.cc:845-867` 的 `BeginWakeWordInvoke()` 注释与无条件
  `SetDeviceState(kDeviceStateConnecting)`；`v2.5.2` `:934-975` 同样存在。
- 问题固件上游版本：`stackchan-mcp` `CHANGELOG.md:17-18` 写明 upstream xiaozhi-esp32 为 `v2.2.6`。
- 官方固件版本与依赖：`firmware/CMakeLists.txt:10` 为 `1.6.2`；`firmware/repos.json:18-21`
  固定 xiaozhi-esp32 `v2.5.2`；官方 patch 未改动 `BeginWakeWordInvoke()`。
- 本机 `stackchan` 虚拟设备 profile 存在（esp32sim、320×240、touch/network/state 等），但列出的
  feature 中没有唤醒词引擎或自建 xiaozhi-esp32-server 的连续两次麦克风唤醒会话夹具，不能执行该路径。

## 未覆盖项

- 硬件 `NOT RUN`：无 StackChan K151 与自建 xiaozhi-esp32-server，未实机复现二次唤醒。
- 虚拟设备 `NOT RUN`：本机 `stackchan` profile 走 esp32sim，虽有显示/触摸/网络/状态与
  `atom-stackchan-microphone-load`，但没有唤醒词引擎或 xiaozhi WebSocket 服务端会话夹具，
  无法驱动“首次会话结束 + WebSocket 保持连接 + 第二次麦克风唤醒”的完整序列；且 `v1.18.0`
  是第三方 `stackchan-mcp` 构建，不在官方仓库。
- 未把作者的自建服务版本纳入验证；该缺陷位于设备侧通道打开前的状态迁移，与服务端实现无关。
- 未修改或重新构建第三方固件，未给出其发布版本；作者需确认其固件来源并向上游 `stackchan-mcp` 反馈。

## 文件

- `report.md`：完整推导、代码位置、上游版本对照与回复策略
- `run.json`：结构化记录
- `evidence/01-issue-thread.md`：原帖正文（0 评论）
- `evidence/02-stackchan-mcp-v1.18.0-source.txt`：问题固件唤醒状态处理源码摘录
- `evidence/03-upstream-comparison.txt`：xiaozhi-esp32 v2.2.6 / v2.4.0 / v2.5.2 对照
- `evidence/04-official-firmware-pin.txt`：官方 StackChan 版本与 xiaozhi 依赖、patch 范围
- `evidence/05-stackchan-mcp-changelog.txt`：stackchan-mcp 的上游版本声明与 v1.18.0 发布记录
- `evidence/06-device-service-summary.json`：本机 profile 能力脱敏摘录
- `evidence/07-reply.md`：GitHub 回复原文

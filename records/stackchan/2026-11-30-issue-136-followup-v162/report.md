# StackChan #136 后续评论：v1.6.2 点击结束与日志判读

## 背景

`m5stack/StackChan#136` 报告 V1.6.0 AI.AGENT 在背景电视语音下自行开启并延续多轮对话。
m5agent 在 2026-11-18 给出源码级分析（`issuecomment-6969507194`）：固定 WakeNet 模型、
`tts stop` 后自动回到 Listening、Listening 期间无设备侧超时，一次误唤醒即可被后续语音延续。

2026-11-30，维护者 Forairaaaaa 追加（`issuecomment-7271386563`）：

1. Listening 时点一次屏幕可结束当前对话；
2. 如果 v1.6.2 仍出现，请告知是 OTA 还是整包烧录，并提供从首次激活到下一条回复的脱敏串口日志，
   用于判断设备是再次唤醒还是停留在同一对话。

本次只回答这两点中可由源码确认的部分，并给出日志判读口径；不重复 11-18 的结论。

## 问题与核对

### 1. 点击结束对话在 v1.6.2 是否仍然有效

调用链（`m5stack/StackChan @ 28b9f0c`）：

- `firmware/main/hal/board/stackchan_display.cc:256-266`：头像面板 `onClick()`，2 秒去抖，
  `is_xiaozhi_ready()` 后调用 `hal_bridge::toggle_xiaozhi_chat_state()`。
- `firmware/main/hal/board/stackchan.cc:845-853`：调用 `Application::ToggleChatState()`。
- xiaozhi `v2.5.2` `main/application.cc:805-819`：`HandleToggleChatEvent()` 在
  `kDeviceStateListening` 分支执行 `protocol_->CloseAudioChannel()`。
- `main/protocols/websocket_protocol.cc:74-77`：WebSocket 直接 `reset()`（没有 goodbye）。
- `main/protocols/websocket_protocol.cc:161-166`：断开回调打印 `Websocket disconnected` 并调用
  `on_audio_channel_closed_`。
- `main/application.cc:570-577`：关闭回调把状态调度回 `kDeviceStateIdle`。

进一步核对 `78/esp-ml307 @ 39638f2`（`firmware/dependencies.lock` 锁定的版本）确认
`~WebSocket()` → `tcp_.reset()` → `EspTcp::Disconnect()` 会在 `was_connected` 为真时同步调用
disconnect callback（`src/esp/esp_tcp.cc:128-152`、`src/web_socket.cc:50-60`、`:179-183`）。
因此 `CloseAudioChannel()` 确实会触发上述关闭回调并回到 Idle，而不是只关 socket。

相反，`Speaking` 状态下的点击走 `AbortSpeaking()`（`application.cc:815-816`），只中止当前回复，
随后仍会进入 Listening。维护者强调“listening 时点击”是准确的，点击必须落在 Listening 窗口。

### 2. v1.6.2 是否改变了对话延续路径

- `main/application.cc:629-638`：`tts stop` 时，非 `kListeningModeManualStop` 的会话仍
  `SetDeviceState(kDeviceStateListening)`。
- `main/Kconfig.projbuild:977-984`：`WAKE_WORD_DETECTION_IN_LISTENING` 默认 `n`；
  v1.6.2 `firmware/sdkconfig.defaults` 未覆盖该项。
- `main/application.cc:1091-1099`：未定义该配置时，Listening 期间关闭唤醒检测。
- `firmware/sdkconfig.defaults:14-15`：v1.6.2 使用 `CONFIG_SR_WN_WN9L_HISTACKCHAN_TTS3=y`，
  相比 v1.6.0 的 WN9 是模型替换。

结论：v1.6.2 仍保留“回复结束 → Listening → 服务端继续把电视语音当作后续输入”的链路，
所以 v1.6.2 上再次出现并不需要新的解释；但 WN9L 在具体房间中的误接受率无法由源码给出。

### 3. 日志如何区分“再次唤醒”与“同一对话”

- `main/application.cc:904`：每次唤醒事件打印
  `Wake word detected: <word> (state: N)`，`N` 为检测时状态。
- `main/application.cc:978`：空闲唤醒经由 `ContinueWakeWordInvoke()` 打开/复用通道后再打印一次
  `Wake word detected: <word>`（无 state）。Speaking 期间的唤醒走 `AbortSpeaking` 分支，不会有第二行。
- Listening 期间唤醒检测关闭，因此“同一对话”继续接收电视语音时不会出现任何 wake 行，
  只会出现服务端 STT 的 `>> ...`（`application.cc:663`）与回复文本 `<< ...`（`:647`）。
- 点击成功结束时会打印 `Websocket disconnected`（`websocket_protocol.cc:162`），随后不应再有 `>>`。

判读口径：窗口内出现 wake 行 = 发生过唤醒事件（state 指明是 Idle 还是 Speaking）；
只有 `>>` / `<<` 而无 wake 行 = 停留在同一服务端会话。

脱敏：保留行类型与时间顺序，替换 `>>` / `<<` 的文本内容，并去掉 MAC、Client-Id、SSID、
激活码/token 等字段。

### 4. OTA 与整包烧录的差别

- `main/ota.cc:355-398`：应用 OTA 只对非活动 app 分区执行 `esp_ota_begin` / `esp_ota_write` /
  `esp_ota_end` / `esp_ota_set_boot_partition`，不写 bootloader、assets（4 MB spiffs）或 NVS。
- `firmware/partitions.csv`：只有 `ota_0` / `ota_1`，没有 `factory`。
- `main/ota.cc:261-267`：版本检查成功后打印 `Running partition: <label>`。

因此：`Running partition: ota_1` 说明当前运行的是被 OTA 切换过去的镜像；`ota_0` 不能区分
OTA 与整包烧录。整包烧录通常会重写 NVS，表现为需要重新配网/重新绑定；OTA 则保留这些状态。
WN9L 在 app 镜像内，OTA 会一并更新。

## 证据等级

`code-level verification`：固定 commit 的源码与依赖锁定版本，未构建、未运行。

## 未覆盖项与风险

- 实机 `NOT RUN`：无 v1.6.2 设备；需要已绑定设备与在线 AI 会话才能复现对话链路。
- 虚拟设备 `NOT RUN`：本机 Device Service 的 `stackchan` profile（qemu-esp32s3）提供触摸/显示/网络，
  但不提供已绑定设备与 AI 会话；误唤醒统计还依赖用户房间的真实音频。
- 构建 `NOT RUN`：未构建 v1.6.2 镜像，无法验证 OTA 后 bootloader 与 app 的兼容性。
- 服务端 `NOT RUN`：xiaozhi 对话服务不在本仓库；本仓库 `server/` 只做设备/App 消息转发与 token，
  不能据此给出服务端 VAD 或超时时长。
- 日志判读依赖设备日志级别为默认 INFO；若用户改过日志级别，wake 行可能缺失。

## 变更范围

无代码改动；仅一条 GitHub 评论与归档。

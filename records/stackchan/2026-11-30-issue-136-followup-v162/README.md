# StackChan Issue #136 v1.6.2 后续：点击结束、重听路径与日志标记

- 日期：`2026-11-30`
- 结果：`REVIEW`
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/StackChan/issues/136
- GitHub 回复：https://github.com/m5stack/StackChan/issues/136#issuecomment-7271386563（待发布后核对）
- 源码版本：`m5stack/StackChan @ 28b9f0c`（v1.6.2）；`78/xiaozhi-esp32 @ v2.5.2`；`78/esp-ml307 @ 39638f2`
- 环境：macOS，源码只读检视；无 v1.6.2 实机；本机 Device Service 有 `stackchan` profile（qemu-esp32s3）

## 结论

维护者在 2026-11-30 补充的两点可以在 v1.6.2 源码中确认或细化：

1. “Listening 时点一下屏幕结束当前对话”在 v1.6.2 仍成立。触摸面板回调调用
   `hal_bridge::toggle_xiaozhi_chat_state()`，`Listening` 状态下映射为 `CloseAudioChannel()`；
   关闭会触发 `Websocket disconnected` 并回到 Idle。设备在 `Speaking` 时点击只会
   abort 回复并重新进入 Listening，因此必须落在 Listening 窗口。
2. v1.6.2 的 `tts stop` 后自动重听逻辑与 v1.6.0 相同，所以 v1.6.2 上仍可能延续同一条链路；
   WN9L 只是模型替换，无法据此断言误接受率下降。

另给出可用于区分“再次唤醒 / 同一对话”的串口日志行，以及 OTA 与整包烧录在源码层面的差别：
应用 OTA 只写非活动 app 槽，保留 bootloader、assets 分区与 NVS。

证据等级为 code-level verification；实机与虚拟设备运行均 NOT RUN。

## 关键证据

- 触摸：`firmware/main/hal/board/stackchan_display.cc:256-266`；桥接 `firmware/main/hal/board/stackchan.cc:845-853`。
- Listening 点击：xiaozhi v2.5.2 `main/application.cc:817-818`（`CloseAudioChannel()`）。
- 断开回调：`main/protocols/websocket_protocol.cc:161-166`（`Websocket disconnected`）→
  `main/application.cc:570-577`（调度回 Idle）。
- 重听：`main/application.cc:629-638`；Listening 期间唤醒检测关闭：`main/Kconfig.projbuild:977-984`、
  `main/application.cc:1091-1099`。
- 日志：`main/application.cc:904`（`Wake word detected: %s (state: %d)`）、`:978`（第二次唤醒日志）、
  `:647` / `:663`（`<<` / `>>` 文本）。
- OTA：`main/ota.cc:355-398` 只对 app 分区做 `esp_ota_write` / `esp_ota_set_boot_partition`；
  `firmware/partitions.csv` 无 `factory` 分区；`main/ota.cc:261-267` 打印 `Running partition`。
- 模型：`firmware/sdkconfig.defaults:14-15`（`CONFIG_SR_WN_WN9L_HISTACKCHAN_TTS3=y`）。

## 文件

- `report.md`：完整分析与限制
- `run.json`：结构化记录
- `evidence/01-v162-tap-path.txt`：v1.6.2 触摸到关闭通道的调用链
- `evidence/02-v162-relisten.txt`：`tts stop` 重听与 Listening 唤醒检测配置
- `evidence/03-log-markers.txt`：串口日志行与脱敏建议
- `evidence/04-ota-vs-fullflash.txt`：OTA 写入范围、分区表与 Running partition
- `evidence/05-reply.md`：GitHub 回复原文

## 未覆盖项

- 实机 `NOT RUN`：无 v1.6.2 设备；对话链路还需要已绑定设备与在线 AI 会话。
- 虚拟设备 `NOT RUN`：本机 `stackchan` profile 提供触摸、显示与网络模型，但 AI.AGENT 需要绑定设备
  与实时 AI 服务，profile 不提供该会话；误唤醒与“是否再次唤醒”还取决于用户房间音频与其日志。
- 构建 `NOT RUN`：未在本机构建 v1.6.2 镜像。
- 服务端 VAD/超时 `NOT RUN`：xiaozhi 对话服务不在本仓库，无法确认其关闭会话的时间。

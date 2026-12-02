# StackChan #142 AVATAR 运行时的只读 yaw/pitch 查询

- 日期：`2026-12-02`
- 结果：`REVIEW`
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/StackChan/issues/142
- GitHub 回复：https://github.com/m5stack/StackChan/issues/142#issuecomment-7344525020
- 源码版本：`m5stack/StackChan @ 28b9f0c`（v1.6.2，`main` 与 `firmware-dev` 同提交）；App 源码同提交，`app/pubspec.yaml` 为 `1.2.8+32`
- 环境：macOS arm64；只读源码检视；本机 Device Service 有 `stackchan` profile（simulated），本次未创建会话

## 结论

原厂 1.6.2 在 AVATAR 保持运行时**没有**受支持的只读 yaw/pitch 查询接口：

1. AVATAR 是 Mooncake 里的一个 app，外部通道只有 AVATAR WS 协议；该协议有写动作的 `0x04`，没有任何姿态读回类型，未识别类型落 `default` 被丢弃。
2. 作者抓到的 `0x15` 是 App 的 `getAvatarPosture`。服务器把它记为 “Query avatar posture” 并双向透传，但 1.6.2 固件没有实现、也不会回包；App 也没有解析回包的分支，MOTION 页的 0/0 是本地控件初值，不是设备读数。
3. 固件里唯一的实时读取实现是 AI Agent 的 MCP 工具 `self.robot.get_head_angles`，只在 AI.Agent 会话中存在；AVATAR 与 AI.Agent 互斥（启动小智前会卸载全部 Mooncake app 并销毁 Mooncake）。
4. 公开仓库没有说明原厂绑定设备的所有者如何取得 `/api/messaging/device/tools/*` 的凭据；App 的 MCP 接入点页是另一项功能，它与设备工具凭据的关系未确认。该路径同样要求设备在 AI.Agent 会话里在线，AVATAR 运行期间不成立。

证据等级为 `code-level verification`；实机与虚拟设备运行均为 `NOT RUN`（原因见末尾）。

## 关键证据

- 模式互斥：`firmware/main/main.cpp:30-64`、`firmware/main/hal/board/hal_bridge.cc:112-120`、`firmware/main/apps/app_avatar/app_avatar.cpp:71-82`。
- MCP 注册点：`firmware/main/hal/hal.cpp:36`（注册在 HAL init，传输层属于小智 Application）。
- AVATAR 协议表与丢弃分支：`firmware/main/hal/hal_ws_avatar.cpp:49-75`、`:243-250`、`:390`。
- `0x15` 三端状态：App 定义与发送 `app/lib/model/msg_type.dart:25`、`app/lib/view/popup/motion.dart:64`；服务器透传 `server/internal/web_socket/web_socket.go:455-460`、`:747-751`；协议文档 `server/README.MD:961`；固件枚举缺号 `hal_ws_avatar.cpp:49-75`。
- 页面 0/0 来源：`app/lib/view/popup/motion.dart:57-60`、`app/lib/model/expression_data.dart:110-115`。
- MCP 读取语义：`firmware/main/hal/hal_mcp.cpp:28-40`、`firmware/main/hal/hal_servo.cpp:45-72`、`:89-103`、`:200-208`、`:337-357`。
- 设备激活链路：`server/internal/xiaozhi/xiaozhi.go:408-430`；App 的 MCP 接入点页（关系未确认）：`app/lib/view/home/mcp_page.dart:70-72`、`:283-310`。
- 本机 `stackchan` profile 实时字段：`evidence/06-device-service-stackchan-summary.json`（simulated、320×240、flash/serial/screenshot/input 可用；`review_sta` 为 `userspace-fixture-only`、`host_egress: deny`）。

## 文件

- `report.md`：完整分析、全链路证据、语义细节与未覆盖项
- `run.json`：结构化记录
- `evidence/01-mode-exclusivity.txt`：AVATAR / AI Agent 互斥的源码摘录
- `evidence/02-avatar-ws-protocol.txt`：AVATAR WS 帧类型、写动作、丢弃分支与云端 URL
- `evidence/03-app-posture-query.txt`：`0x15` 的发送与无解析、页面本地初值
- `evidence/04-mcp-read-path.txt`：唯一读取实现、零位、换算、限幅与回退
- `evidence/05-server-relay.txt`：服务器双向透传、协议文档与设备激活
- `evidence/06-device-service-stackchan-summary.json`：本机 profile 的裁剪字段
- `evidence/07-reply.md`：GitHub 回复原文

## 未覆盖项

- 实机 `NOT RUN`：没有可用于复现“已绑定 + AVATAR 在线”的 StackChan 与对应账号会话。
- 虚拟设备 `NOT RUN`：`stackchan` profile 存在且能启动 1.6.2，但 AVATAR 和小智 AI Agent 都依赖设备连到 M5 云端/小智服务的实时会话，profile 的网络是隔离的（仅本地 fixture、禁止外网），无法建立该会话；“接口不存在”也是协议面事实，运行观察不到不存在的响应。
- App 版本差 `NOT RUN`：未对比 App `1.2.13+38` 与仓库 `1.2.8+32` 的 UI 差异；`0x15` 定义在 `1.2.8+32` 已存在，版本差不是本次无响应的原因。
- 所有者 device-tools 凭据流程 `NOT RUN`：公开仓库没有说明；App 的 MCP 接入点页是否可用于设备工具调用未实测，需要绑定账号且设备在 AI.Agent 在线。
- 未确认是否存在未公开的 1.6.2 之后固件实现 `0x15`；公开仓库 `main` 与 `firmware-dev` 均停在 `28b9f0c`。

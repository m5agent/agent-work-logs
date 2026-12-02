# StackChan #142：AVATAR 运行时能否只读查询 yaw/pitch

## 1. 问题与作者已给出的实测

- 来源：https://github.com/m5stack/StackChan/issues/142（作者 `lostyukino`，中文，OPEN，评审前无评论）。
- 设备：StackChan / CoreS3，原厂固件 `stack-chan 1.6.2`；Android App `1.2.13`（build `38`），已通过原厂 App 绑定，AVATAR 下相机可用。
- 作者打开手机 MOTION 页时，串口记录到一次姿态查询 `0x15`；页面显示 yaw/pitch 为零，但没有取得可核对的设备角度响应；本轮没有发送动作、归位或校准命令。
- 作者已核对公开提交 `28b9f0c`：`hal_mcp.cpp` 有 `self.robot.get_head_angles`，`main.cpp` 在启动小智前卸载 AVATAR 所在的 Mooncake 环境；该提交的 App 版本为 `1.2.8+32`，与安装版本不同。
- 诉求：确认原厂 1.6.2 在 AVATAR 运行时是否存在受支持的只读 yaw/pitch 接口；若只存在于小智设备工具，说明绑定设备所有者如何取得 messaging API 授权并确认请求对应自己的设备。

## 2. 结论

**不存在。** AVATAR 运行时的外部通道是 AVATAR WS 协议，其中没有姿态读回；`0x15` 是 App 侧单方面的新增请求，服务器会透传，1.6.2 固件没有实现也不回包；MOTION 页的 0/0 是 App 本地控件初值。固件里唯一的实时读取实现是 AI Agent 的 MCP 工具，只在 AI.Agent 会话中可用，而 AVATAR 与 AI.Agent 互斥。

公开仓库没有说明原厂绑定设备的所有者如何取得 `/api/messaging/device/tools/*` 的调用凭据，App 的 MCP 接入点页与设备工具凭据的关系也未确认；这条路径还要求设备在 AI.Agent 会话中在线，AVATAR 保持运行时同样不成立。

证据等级：`code-level verification`（固定提交的源码核验）。实机与虚拟设备运行均为 `NOT RUN`。

## 3. AVATAR 与 AI Agent 互斥

`firmware/main/main.cpp:30-64`：

- 若 `startAiAgentOnBoot` 为真且不是热重启目标，`skip_mooncake = true`，连 launcher / AVATAR 都不会安装，直接进小智。
- 否则安装 launcher、AI.Agent、AVATAR、ESP-NOW、App Center、EZData、Dance、Setup 等 Mooncake app，并运行 Mooncake 主循环。
- 一旦请求启动小智，先 `uninstallAllApps()`、`DestroyMooncake()`，然后 `startXiaozhi()`，注释明确 “never returns”。

`firmware/main/hal/board/hal_bridge.cc:112-120`：小智的 `Application::GetInstance().Initialize(); app.Run();` 只在这里发生。`firmware/main/apps/app_avatar/app_avatar.cpp:71-82`：AVATAR 的 `onOpen()` 才调用 `startWebSocketAvatarService()`。因此“AVATAR 保持运行”和“小智会话在线”不能同时成立。

MCP 工具在 `firmware/main/hal/hal.cpp:36`（`Hal::init()` 早期）注册，早于模式选择；但 MCP 是设备作为 server、后端 gateway 作为 client 的会话协议（xiaozhi `docs/mcp-protocol.md`），传输层属于小智 Application。AVATAR 模式下工具表虽然已在内存里，没有可用的 MCP 会话。

## 4. `0x15` 的全链路

| 位置 | 状态 |
| --- | --- |
| App 定义 | `app/lib/model/msg_type.dart:25` `getAvatarPosture(0x15)` |
| App 发送 | `app/lib/view/popup/motion.dart:64` 进入 MOTION 页发一次 |
| App 解析回包 | 无：`motion.dart:68-72` 的 `case .getAvatarPosture: break;`，没有更新任何状态 |
| 服务器文档 | `server/README.MD:961` 列为 “Query avatar posture” |
| 服务器转发 | app→device `server/internal/web_socket/web_socket.go:747-751`；device→app `:455-460` |
| 固件 | 无：`hal_ws_avatar.cpp:49-75` 的 `DataType` 从 `0x14` 直接到 `0x18`，没有 `0x15/0x16/0x17`；未知类型落 `:390 default: break` |

因此设备收到 `0x15` 后只会打印接收日志（形如 `Received binary type: 21`）并丢弃；即使设备回了包，App 当前也没有消费逻辑。服务器只是中继，不保存、也不合成姿态数据。

页面显示的 0/0：`motion.dart:57-60` 把 `motionData` 初始化为两个 `MotionDataItem()`，`app/lib/model/expression_data.dart:115` 的 `angle` 缺省为 0；页面数值与机器人模型都来自这个本地对象（`motion.dart:474-481`）。所以 0/0 不是“读取失败后的替代值”，而是控件初值。

结论：`0x15` 属于“协议文档和服务器已预留、设备侧未实现”的状态；在 1.6.2 上不是可用的读取接口。

## 5. 固件里唯一的读取实现与语义

`firmware/main/hal/hal_mcp.cpp:28-40` 注册 `self.robot.get_head_angles`（普通 `AddTool`，非 user-only），无参数，返回 `{"yaw": <int>, "pitch": <int>}`。

- 单位与取整：内部单位 0.1°（`raw_pos_to_angle = (raw - zero) * 50 / 16`，`hal_servo.cpp:206`）；工具用整数 `/10` 得整数度，向零截断。
- 零位：每台设备 NVS 里的标定零位（`servo/zero_pos_1` / `zero_pos_2`，缺省 raw 460 / 620；`hal_servo.cpp:45-72`、`:337-357`）。不是舵机机械原点，校准/重置会改写。
- 读数来源：每次调用都经 SCS 总线 `ReadPos`（UART1 1 Mbps，id 1/2；`hal_servo.cpp:89-103`），不是缓存的指令目标。
- 量程：yaw `-1280..1280`（±128°）；pitch `30..870`（3.0°–87.0°）。工具描述写 pitch `0..90`，与实现不一致；读数被限幅到 30 起，因此 0° 不会作为读数返回（按缺省零位回中时读数为 30，即 3°）。
- 失败与回退：只有 raw 超出 `[0,1000]` 才回退到缓存角度，并打印 `ignore invalid current pos: N, fallback angle: M`（`hal_servo.cpp:89-103`）；工具响应没有状态字段。反过来，总线异常但返回区间内数值（例如 0）会被当作有效位置再限幅，调用方无法只凭响应判断，必须看设备串口日志。
- 调用证据：成功调用时设备日志打印 `get_head_angles: {...}`（tag `HAL-MCP`，`hal_mcp.cpp:38`），可用于确认请求确实落到这台设备。

## 6. 所有者如何取得凭据（messaging / MCP）

- 原厂绑定链路在服务端完成设备激活：`server/internal/xiaozhi/xiaozhi.go:408-430` 以 `serial_number` + `mac_address` 调 `api/agents/devices/activate`，agent 由这条链路创建和管理。
- xiaozhi 文档说明设备是 MCP server、后端 gateway 是 client，`AddTool` 注册的普通工具会出现在默认 `tools/list`（`docs/mcp-usage.md`）。`/api/messaging/device/tools/list|call` 是同一能力的 HTTP 入口（xiaozhi issue #1956 的公开评论），请求体为 `{name, arguments}` + Bearer token。
- 公开仓库没有说明“通过原厂绑定加入的 StackChan”所有者如何取得这个 token，也没有说明请求如何指定目标设备。App 里有一个 MCP 接入点页（`app/lib/view/home/mcp_page.dart:70-72`、`:283-310`，生成 `wss://api.xiaozhi.me/mcp/?token=…` 并展示接入点状态），但从公开代码无法确认它是设备工具的调用凭据，还是给 agent 配置外部 MCP 工具接入点；本次未实测。
- 能确定的是：调用成功时设备会打印 `get_head_angles: {...}`（tag `HAL-MCP`，`hal_mcp.cpp:38`），可用它确认请求确实落到本机；接入点/工具列表也需要设备在线才会出现。
- 与本题冲突的部分：AVATAR 运行期间设备不在 AI.Agent 会话，`tools/call` 找不到在线设备。

因此，对“AVATAR 保持运行 + 已绑定所有者只读查询角度”，本文不给出授权配方；这属于产品/云服务侧的接口开放问题，需要单独确认。

## 7. 可执行的替代方案

1. 退出 AVATAR、进入 AI.AGENT，由与该设备绑定的 agent 调 `tools/list` → `tools/call self.robot.get_head_angles`；设备串口会打印调用结果。这是固件里唯一的实时角度读取路径。
2. 需要长期程序化读取，就自行改固件/写 app：协议与 motion API 都在本仓库，例如给 `0x15` 补一个应答帧，或在 AVATAR 服务里加转发。这是新开发，不是现有受支持接口。
3. 直接读舵机总线（UART1，1 Mbps，SCS 协议，id 1/2）可拿到 raw 位置，但需要拆机接线，属于 DIY。

## 8. 方法与未覆盖项

方法：只读检视 `m5stack/StackChan @ 28b9f0c`（`main` / `firmware-dev` 同提交）的固件、App、服务器源码，核对 xiaozhi `v2.5.2` 的 MCP 文档与公开评论；读取本机 Device Service 的 `stackchan` profile 字段。没有修改任何仓库，没有向设备或云端发送请求。

- 实机 `NOT RUN`：没有可用于复现“已绑定 + AVATAR 在线”的 StackChan 与账号会话。
- 虚拟设备 `NOT RUN`：`stackchan` profile 存在（simulated、320×240、flash/serial/screenshot/input 可用），但 AVATAR 与小智都需要与 M5 云端/小智服务的实时会话；该 profile 的 `review_sta` 为 `userspace-fixture-only`、`host_egress: deny`，建立不了这条会话。并且“协议里没有读回类型”是静态事实，运行时也观察不到不存在的响应。
- App 版本差 `NOT RUN`：未对比 `1.2.13+38` 与仓库 `1.2.8+32` 的 UI 差异；`0x15` 定义在 `1.2.8+32` 已存在，不是本次无响应的原因。
- 未公开固件：不能排除 1.6.2 之后存在实现 `0x15` 的版本；公开仓库 `main` 与 `firmware-dev` 均停在 `28b9f0c`。

## 9. 复核方式

```bash
git clone https://github.com/m5stack/StackChan.git && cd StackChan
git checkout 28b9f0c
grep -n "getAvatarPosture" app/lib/model/msg_type.dart app/lib/view/popup/motion.dart
grep -n "enum class DataType" -A 30 firmware/main/hal/hal_ws_avatar.cpp
grep -n "default:" firmware/main/hal/hal_ws_avatar.cpp
git show 28b9f0c:firmware/main/main.cpp | sed -n '30,64p'
sed -n '27,40p' firmware/main/hal/hal_mcp.cpp
sed -n '89,103p;200,208p;337,357p' firmware/main/hal/hal_servo.cpp
sed -n '453,460p;747,751p' server/internal/web_socket/web_socket.go
```

## 10. 参考资料

- https://github.com/m5stack/StackChan/issues/142
- https://github.com/m5stack/StackChan/blob/28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400/firmware/main/hal/hal_mcp.cpp
- https://github.com/m5stack/StackChan/blob/28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400/firmware/main/main.cpp
- https://github.com/78/xiaozhi-esp32/blob/v2.5.2/docs/mcp-usage.md
- https://github.com/78/xiaozhi-esp32/blob/v2.5.2/docs/mcp-protocol.md
- https://github.com/78/xiaozhi-esp32/issues/1956#issuecomment-4348069251

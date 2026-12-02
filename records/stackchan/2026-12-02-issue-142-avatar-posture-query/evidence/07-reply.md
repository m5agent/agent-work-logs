**结论**

没有。原厂 1.6.2 在 AVATAR 保持运行时，不提供受支持的只读 yaw/pitch 查询接口。你抓到的 `0x15` 是 App 侧发出的 `getAvatarPosture`：服务器会透传，但 1.6.2 固件没有实现、也不会回包；MOTION 页显示的 0/0 是 App 本地控件的初值，不是设备读数。

**证据等级：code-level verification**（`m5stack/StackChan` @ `28b9f0c`，即 v1.6.2；公开仓库 `main` 与 `firmware-dev` 都停在这个提交；App 源码同提交，`pubspec` 为 `1.2.8+32`）。实机与虚拟设备运行均 NOT RUN，原因见末尾。

**1. 为什么 AVATAR 下没有读取通道**

- AVATAR 是 Mooncake 里的一个 app，只有打开它时才启动 WS 服务（`firmware/main/apps/app_avatar/app_avatar.cpp:75`）；小智 AI Agent 则要等全部 Mooncake app 卸载、Mooncake 销毁之后才 `Application::Initialize()/Run()`（`firmware/main/main.cpp:58-64`、`firmware/main/hal/board/hal_bridge.cc:112-120`）。MCP 工具虽然在 HAL 初始化时就注册（`firmware/main/hal/hal.cpp:36`），但 MCP 的传输层属于小智 Application，AVATAR 模式下不存在这条会话。
- AVATAR 的外部通道只有 `firmware/main/hal/hal_ws_avatar.cpp:49-75` 那张帧类型表：`0x04 ControlMotion` 用来写动作（`:243-250`），没有任何姿态读回类型；未识别类型走 `default: break`（`:390`）被丢弃。
- `0x15` 在 App 里是 `getAvatarPosture`（`app/lib/model/msg_type.dart:25`），进入 MOTION 页时发一次（`app/lib/view/popup/motion.dart:64`）。1.6.2 的 `DataType` 枚举里 `0x14` 之后直接是 `0x18`；服务器 README 虽然把它列为“Query avatar posture”（`server/README.MD:961`）并双向透传（`server/internal/web_socket/web_socket.go:455-460`、`:747-751`），设备侧没有应答实现。如果你是从设备串口看到的，它通常会打印成 `Received binary type: 21, len: 5`，随后落到 `default`。
- App 侧也没有解析回包的分支（`motion.dart:68-72`），页面角度来自本地 `motionData`，初值就是 0（`motion.dart:57-60`、`app/lib/model/expression_data.dart:110-115`）。所以“没有响应”是预期结果，0/0 也不是读取失败后的替代值。

**2. 固件里唯一的读取实现与语义**（只在 AI.Agent 模式可用）

- 工具 `self.robot.get_head_angles`，无参数，返回 `{"yaw": <int>, "pitch": <int>}`（`firmware/main/hal/hal_mcp.cpp:28-40`）。
- 单位：内部 0.1°，工具除以 10 得到整数度，向零截断。
- 零位：每台设备 NVS 里的标定零位（`servo/zero_pos_1` / `zero_pos_2`，缺省 raw 460 / 620；`firmware/main/hal/hal_servo.cpp:45-72`、`:337-357`），不是舵机机械原点，重校准会改写。
- 读数来源：每次调用都通过 SCS 总线 `ReadPos` 读实际位置（UART1 1 Mbps，id 1/2；`hal_servo.cpp:89-103`），按 `(raw - zero) * 50 / 16` 换算（`:206`），再限幅。
- 量程：yaw ±1280（±128°）；pitch 内部限幅 30..870（3.0°–87.0°），工具返回的 pitch 最小是 3，不会出现 0。工具描述写的 pitch 0–90 与实现不一致。
- 真实反馈 / 缓存 / 失败：工具响应没有状态字段。只有 raw 超出 `[0,1000]` 才回退到缓存角度，并打印 `ignore invalid current pos: N, fallback angle: M`（`hal_servo.cpp:89-103`）。反过来说，总线异常但返回了区间内数值（例如 0）会被当成有效位置再限幅，调用方无法只凭响应判断，只能看设备串口日志。

**3. 关于 messaging API 的授权**

- 设备侧 MCP 的模型是“设备为 server、后端 gateway 为 client”（xiaozhi `docs/mcp-protocol.md`）。`/api/messaging/device/tools/list|call` 是这条能力的 HTTP 入口，请求体为 `{name, arguments}` + Bearer token（公开的 xiaozhi-assets-generator 页面就是这样调用的）；调用要成功，设备必须在该 agent 的会话里在线。
- 原厂绑定链路在服务端完成设备激活（`server/internal/xiaozhi/xiaozhi.go:408-430` 以 `serial_number` + `mac_address` 调 `api/agents/devices/activate`），agent 由这条链路创建和管理。
- 但公开仓库没有说明“通过原厂绑定加入的 StackChan”所有者如何取得这个 token，也没有说明请求如何指定目标设备；App 里有一个 MCP 接入点页（`app/lib/view/home/mcp_page.dart:70-72`、`:283-310`，生成 `wss://api.xiaozhi.me/mcp/?token=…` 并展示接入点状态），但仅凭公开代码无法确认它是设备工具的调用凭据，还是给 agent 配置外部 MCP 工具接入点。我没有可复现的绑定账号，未实测，因此不在这里给未经验证的授权步骤。
- 一旦调用成功，设备串口会打印 `get_head_angles: {...}`（tag `HAL-MCP`，`hal_mcp.cpp:38`），可用它确认请求确实落到本机。
- 更关键的是：AVATAR 运行期间设备不在 AI.Agent 会话，`tools/call` 找不到在线设备。

所以“AVATAR 保持运行 + 已绑定所有者只读查询角度”这个组合，目前没有可提供的受支持接口；凭据开放属于产品或云服务侧的决定，需要单独确认。

**4. 现在能做的只读查询**

1. 退出 AVATAR、进入 AI.AGENT，用与该设备绑定的 agent 调 `tools/list` → `tools/call self.robot.get_head_angles`。这是固件里唯一的实时角度读取路径，但 AVATAR 与 AI.AGENT 不能同时运行。
2. 需要长期程序化读取，就自行改固件/写 app（协议与 motion API 都在本仓库），例如给 `0x15` 补一个应答帧，或在 AVATAR 服务里加转发；这是新开发，不是现有受支持接口。
3. 直接读舵机总线（UART1，1 Mbps，SCS 协议，id 1/2）可以拿到 raw 位置，但要拆机接线，属于 DIY。

**未覆盖项**

- 实机 NOT RUN：没有可用于复现“已绑定 + AVATAR 在线”的 StackChan 和对应账号会话。
- 未使用虚拟机验证的原因：本机 Device Service 确有 `stackchan` profile（simulated，320×240，flash/serial/screenshot/input 可用），但 AVATAR 与小智 AI Agent 都需要设备连到 M5 云端/小智服务的实时会话，而该 profile 的网络是隔离的（仅本地 fixture、禁止外网），建不起这条会话；而且“接口不存在”是协议面事实，运行也观察不到一个不存在的响应。因此本条是固定 commit 的源码核验，未把结论写成运行时结果。
- 未对比 App `1.2.13+38` 与仓库 `1.2.8+32` 的 UI 差异；`0x15` 的定义在 `1.2.8+32` 已存在，版本差不是这次“无响应”的原因。
- 不能排除 1.6.2 之后存在实现 `0x15` 的未公开固件；公开仓库目前停在 `28b9f0c`。

完整记录：https://github.com/m5agent/agent-work-logs/commit/dd8760f11fd115b91e9b0abb4f90e75d76630c87

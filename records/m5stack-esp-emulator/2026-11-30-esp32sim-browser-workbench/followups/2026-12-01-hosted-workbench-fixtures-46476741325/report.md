# #255 正式 Pages 原例程复跑

虚拟设备验证。[正式部署 46476741325](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46476741325) 从工作台 `9d90b90e3cdc3ba00b9e020e5607a2dd4c7a89c3` 与 esp32sim `b4f231005cf48d8d3d539929f711ff04c3bb4c8b` 构建。线上清单 SHA-256 `e42b4f52cb348ee3f9fb4691020ee3f497b817c9347e39bd76c121cbabcdf89b`。从 HTTPS 读取 8 项工作台、运行时及 WASM 资源，长度和 SHA-256 均与该清单相符。运行时 WASM SHA-256 为 `300bff3079358e01015cbec5233c710b178eeb9c4367b0843bc25ffd689d9227`。34 条复跑检查通过，原文件的源码和帧 SHA-256、控制器回执见摘要。

| 路径 | 浏览器来宾结果 |
| --- | --- |
| QRCode Module | 自动、连续、感应和脉冲四份原例程实际读取 `M5-QR-2/1/5/4`，屏幕显示相同内容。未挂模块对照无识别结果。 |
| FACES | Calculator、Keyboard、Gamepad 三份原例程显示输入。方向键按下和松开分别更新，未挂模块或未输入的控制动作受各自会话限制。 |
| ENV | 两份原例程在实际 I²C 读数变化后更新图表或数值。各自用无传感器的原码会话检查了缺失路径。 |
| Modbus RTU | 原主站的线圈和保持寄存器命令抵达对端，原从站接受读写，显示 `0x1234` 的十进制 4660。未挂接时未得到这些响应。 |
| WLAN、TCP Client、MQTT | 原例程使用受限会话对端和本地数据。三份原例程各有对端关闭控制。MQTT 来宾订阅后发送 `textarea0`，屏幕显示 `fixture:textarea0`。 |
| TCP Server | 原例程在浏览器接受两个明确的输入，来宾显示 `M5-IN-A/B`；未建对端时未收到数据。 |
| USB HID 原生口 | 原 Keyboard 与 Mouse 用来宾控制器枚举和接收 HID，移除后输入被拒绝。 |
| Arduino RTC | 独立于 208 个 UIFlow2 项。用原固件和受限 SNTP 前置条件观察来宾 RTC，离线控制保留。 |
| ADV CAP 回归 | CC1101、LoRa868、LoRa1262 三组仍能在两个会话配对。配对前和断开后无接收，Stop 后均为 0 Worker。 |

CoreS3 UIFlow2 v2.5.3 固件为 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`，Cardputer ADV 同版本为 `b6255f6af5ad10236380eae09a76b44ca174b5c4de391aef16413bdc590952bd`。Arduino RTC 独立固件为 `cf450835c9b8d88f815272158040afee79f0d88cf32b1f46add9bd783b8ab00d`。

208 条矩阵进度为 35 条语义验证通过、33 条基本运行、96 条缺附件、6 条缺对端、2 条待验证输入或资源、36 条已定位文档/固件 API 问题。36 条含单独复现的 26 条官方原例程导入缺陷。后续批次继续按同一固件、真实控制路径和未挂接对照验收。

MQTT 首轮订阅成功，点击后没有发布。第二轮收到发布和回显，但停止原程序后再读已销毁控件的额外探针失败。第三轮操作原界面，滑动后查看回显，未改原程序，确认对端回执、无对端控制和 Worker 回收。

[HTTPS 读回与逐用例证据](evidence.summary.json)

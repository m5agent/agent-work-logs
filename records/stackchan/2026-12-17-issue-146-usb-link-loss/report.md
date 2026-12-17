# StackChan Issue #146：舞蹈期间 USB 串口消失但整机不复位

## 背景与新增现象

`m5stack/StackChan#146` 原帖讨论的是连续舵机运动几秒后整机掉 USB 并复位（SKU K151）。前两轮已把
AXP2101 过流与 FH9261 电芯保护假设排除，并把仅底座口复现的差异归因到 Ring 板旋转触点 / `CON4` /
`F1` 的底座 USB 输入路径（见 `../2026-12-10-issue-146-followup-duty-cycle/`）。

2026-12-17T08:34:31Z，`Don-Steel` 报告同一机型上的“较轻形式”：自定义固件基于 `xiaozhi-esp32` v2.6.0
（ESP-IDF 6.1.1，board `m5stack/stackchan`），USB 接 Windows PC，115200 串口日志：

- 整段舞蹈（yaw+pitch 连续关键帧、扬声器放音乐）期间 Windows 上的 USB 串口消失约 18 s，等于舞蹈长度，
  之后回来；两次舞蹈都如此；
- 整机仍在运行：自身日志 `uptime` 连续，PC 侧 Wi-Fi WebSocket 从未断开，无 brownout/复位日志；
- 一次短语音回复（可能带一个头部姿态）串口消失约 5 s；
- 作者下一步计划 A/B 底座 USB-C 与 CoreS3 自身 USB 口、PC 与 5 V / 2 A 充电头。

## 分析

`uptime` 连续且 Wi-Fi 不断，排除整机掉电复位；消失的是主机侧 USB 链路/枚举。与时长精确跟随动作一致的可能路径：

1. **底座 USB 通路接触loss**：底座口进线时 VBUS、D+、D- 经旋转触点与 `CON4`；持续 yaw 运动可使
   `TP2=USB_DP`/`TP4=USB_DM` 或 `TP3=USB_5V` 短暂开路，舞蹈结束回位后恢复。
2. **PC 主机口 VBUS 过流保护**：主机口切断 VBUS 而电池维持整机；Windows 侧 COM 口消失，负载下降/保护恢复后回来。
   短语音回复只有一个头部姿态却断约 5 s，更支持此路径（或固件/驱动侧 USB 处理），需要实测区分。

作者原计划的 5 V / 2 A 充电头 A/B 只能验证是否复位/掉电，充电头没有数据对，不能观察本次的“仅 USB 链路丢失”。
有判别力的是同一 PC、同一根线分别接底座 USB-C 与 CoreS3 USB-C：

- CoreS3 口串口保持 → 底座 USB 通路；配合 USB 电压/电流表区分 VBUS 塌陷（查 Windows 系统日志 USB 过流/端口复位）
  与 VBUS 稳定但 D+/D- 断开。
- CoreS3 口也丢串口 → 排除底座触点；换 PC 口/带电源 Hub，再查固件 USB 栈或 Windows 串口驱动。

## 证据等级

- **code-level verification**：复用上一轮公开原理图的底座 USB 路径/触点/`CON4` 结论；只读核对
  `78/xiaozhi-esp32` v2.6.0 `boards/m5stack/stackchan/config.h`（舵机 UART1 GPIO6/7，无 USB 引脚复用）。
- 同时引用作者本轮实测（uptime、Wi-Fi、断口时长）。
- **hardware validation: NOT RUN** — 本机无 K151。
- **virtual-device validation: NOT RUN** — 已查本机 Device Service `/api/v1/devices`（`http://127.0.0.1:8787`），
  `stackchan` profile 存在（`esp32sim`、`m5stack-stackchan`），但无 VBUS/USB 枚举链路丢失/接触电阻模型，无法表达
  该场景；未创建会话。

## 未覆盖项

- 底座口 VBUS 波形、D+/D- 通断、触点接触电阻与 Windows USB 事件日志均未采集。
- 无法确认串口消失是设备重新枚举还是仅数据中止。
- 作者当前线插口与 5 s 断口时头部是否运动未明，已在评论中索取。

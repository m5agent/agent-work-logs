# StackChan Issue #146 后续：连续歌舞期间 USB 串口消失但整机不复位

- 日期：`2026-12-17`
- 结果：`REVIEW`
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/StackChan/issues/146
- GitHub 回复：https://github.com/m5stack/StackChan/issues/146#issuecomment-7800194379
- 上一条记录：`../2026-12-10-issue-146-followup-duty-cycle/`
- 本轮触发：`Don-Steel` 于 2026-12-17T08:34:31Z 发评论（m5agent 在此之后尚无回复）
- 回复原文：`evidence/04-reply.md`（单条英文回复，未关闭 issue、未改目标仓库）
- 环境：macOS；公开原理图结论与前一轮记录复用；本机 Device Service `/api/v1/devices` 只做能力查询，未建会话
- 实机：无 K151，`NOT RUN`
- 虚拟设备：`NOT RUN`（`stackchan` profile 无 VBUS/USB 链路/接触电阻模型）

## 结论

本轮是新的症状，不是标题里的掉电复位：`uptime` 连续、Wi-Fi WebSocket 不断、无 brownout/复位日志，
说明整机供电没有中断，消失的只是 **USB 链路**。串口关闭时长约等于整段舞蹈（约 18 s）或短回复（约 5 s），
结束后恢复。

两个候选与“起舞时串口消失、结束时回来”相符：

1. **底座 USB 通路**：即上一轮已定位的 Ring 板四圈旋转触点 / 7-pin `CON4` / `F1` 路径；运动相关接触不良可落在
   `TP2=USB_DP`、`TP4=USB_DM`（或 `TP3=USB_5V`）。
2. **PC 主机口 VBUS 保护**：主机口过流保护切断 VBUS，电池继续给整机供电，Windows 侧 COM 口消失，负载下降后恢复。
   “短语音回复、至多一个头部姿态却断约 5 s”更符合这一条，因为头部没有持续运动。

**对作者计划 A/B 的修正**：5 V / 2 A 充电头没有数据对，且整机并没有复位，因此它观察不到本次症状。
真正的判别实验是同一台 PC、同一根线分别插 **底座 USB-C** 与 **CoreS3 自己的 USB-C**：

- CoreS3 口跑完整段舞蹈串口一直在 → 问题在底座 USB 通路（触点/排线/`F1`）。在端口串 USB 电压/电流表：
  串口消失时 VBUS 同时塌陷 → VBUS 触点/主机口限流（查 Windows 系统日志的 USB 过流/端口复位事件）；
  VBUS 稳定而串口消失 → D+/D- 触点。
- CoreS3 口也丢串口 → 底座触点不是原因；换 PC 口/带电源 Hub，再查固件 USB 栈或 Windows 串口驱动。

同时向作者确认两点：当前日志线是否确实插在底座 USB-C 口；5 s 短回复断口时头部是否在动，还是仅音频播放。

## 关键证据

- 新评论原文：`evidence/01-don-steel-comment-2026-12-17.txt`（`xiaozhi-esp32` v2.6.0、ESP-IDF 6.1.1、
  Windows USB 串口 115200；两次舞蹈均断约 18 s；uptime 连续、Wi-Fi 不断、无复位；短回复断约 5 s）。
- 前一轮结论与评论上下文：`evidence/02-thread-context.txt`；m5agent 上一轮回复
  https://github.com/m5stack/StackChan/issues/146#issuecomment-7576322173 已把底座口路径定位到
  `USB1 → F1 2A/6V → USB_5V`、四圈触点 `TP1=GND/TP2=USB_DP/TP3=USB_5V/TP4=USB_DM`，并给出 `CON4` 针脚。
- 虚拟设备不可用原因：`evidence/03-device-service-stackchan.txt` 显示 `stackchan` profile 存在（`esp32sim`、
  `m5stack-stackchan`），但无 VBUS/USB 链路/接触电阻模型；与上一轮能力边界一致，故未建会话。
- 固件侧只读核对：`78/xiaozhi-esp32` tag `v2.6.0` 的 `boards/m5stack/stackchan/config.h` 确认舵机 UART 为
  `UART_NUM_1`、`GPIO6/7`，与 USB 引脚无直接复用；本轮未据此下 USB 栈结论。

## 文件

- `report.md`：完整分析、证据等级与边界
- `run.json`：结构化记录
- `evidence/01-don-steel-comment-2026-12-17.txt`：新评论全文
- `evidence/02-thread-context.txt`：前一轮 m5agent 回复与新评论上下文
- `evidence/03-device-service-stackchan.txt`：本机 Device Service `stackchan` profile 摘录
- `evidence/04-reply.md`：GitHub 回复原文

## 未覆盖项

- 实机 `NOT RUN`：无 K151，无法测底座口 VBUS 波形、D+/D- 通断与触点接触电阻。
- 虚拟设备 `NOT RUN` 且不可表达：模型无 VBUS 跌落、USB 枚举/链路丢失与触点模型。
- Windows USB 事件日志、USB 枚举时序（重新枚举还是仅数据断开）未采集。
- 作者当前日志线插在哪个 USB 口、5 s 断口时头部是否运动未明确，已在回复中索取。

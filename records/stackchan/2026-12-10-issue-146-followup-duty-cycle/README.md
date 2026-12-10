# StackChan Issue #146 后续：仅底座 USB 口复现 → 底座 USB 输入/旋转触点路径

- 日期：`2026-12-10`
- 结果：`REVIEW`
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/StackChan/issues/146
- GitHub 回复：https://github.com/m5stack/StackChan/issues/146#issuecomment-7576322173
- 上一条记录：`../2026-12-09-issue-146-servo-power-reset/`
- 本轮触发：作者 `codehz` 于 2026-12-10T05:27:59Z 发评论，05:34:34Z 编辑追加三段实测
- 回复原文：`evidence/06-reply.md`（单条英文回复，未关闭 issue、未改目标仓库）
- 环境：macOS；公开原理图文本、StackChan 固件 `main@8d3675f` 只读检视；本机 Device Service profile 只做能力查询，未建会话
- 实机：无 K151，`NOT RUN`
- 虚拟设备：`NOT RUN`（模型无 VBUS/掉电/接触电阻模型，INA226 为固定注入值）

## 结论

作者本轮新增的关键实测是**供电口差异**：底座 USB 口供电时，快速 yaw 会出现 JTAG/USB 链路瞬断，
pitch 往复会同时断链路并整机掉电；改从 CoreS3 自身 USB 口供电则都不复现。这条把上一轮的
“电芯侧 FH9261 放电过流锁存”假设基本排除：舵机供电在两种接法下完全相同
（`BAT+ → TPS61088 → Q3 → VM`），若故障在电池/舵机轨，换供电口不会改变结果。

供电口差异真正改变的，是**底座 USB 通路**。公开原理图里 Ring 板的 USB-C 经 `F1 2A/6V` 后接
`USB_5V`，而 Ring 板四个同心触点正好是 `TP1=GND、TP2=USB_DP、TP3=USB_5V、TP4=USB_DM`：
从底座口进线时，VBUS 与 D+/D− 都要经过旋转触点才到 CoreS3；直接从 CoreS3 口进线则不经过。
这与两级症状一致——yaw 扫动让触点滑动，先表现为链路瞬断；pitch 带重力负载、电流更大，
扰动到 VBUS/GND 时才整机掉电。

同一 7-pin 1.25 mm 排线（`CON4`）上，pin1-4 是 `USB_5V/USB_DM/USB_DP/GND`，pin5-7 是
`Servo_SIG/VM/BAT+`：舵机轨与 USB 电源/数据对共用连接器和地针，耦合路径成立。

**未闭合点**：电池仍有 4.18–4.22 V，仅 VBUS 扰动为何能让整机复位，取决于 AXP2101 在 VBUS
跌落时的 power-path 行为，原理图无法判定。这需要实测（底座口 INA/USB 表 + 必要时 CoreS3 侧 VBUS）。

## 关键证据

- 供电口差异与两级症状：作者评论原文（`evidence/01-issue-thread.txt`）。
- 底座 USB 路径：Ring 板 `USB1` → `F1 2A/6V` → `USB_5V`；四圈触点 `TP1=GND、TP2=USB_DP、
  TP3=USB_5V、TP4=USB_DM`（`evidence/04-usb-path-schematic.txt`，图 `856c1ae467b5`）。
- 共连接器：`CON4 Header 1.25-7` pin1-4 = USB，pin5-7 = `Servo_SIG/VM/BAT+`
  （`evidence/04-usb-path-schematic.txt`，图 `9db48f62a793`）。
- 舵机供电与供电口无关：`BAT+ → TPS61088 → Q3 → VM`（见上一条记录 `evidence/05-power-path-excerpt.txt`）。
- 通过/失败的动作差异：SETUP 的 SERVO TEST 每步一次 90° 移动后空转 1800 ms（`_step_delay_ms=1800`、
  `_move_speed=500`）；DANCE 是整段 keyframe 时间线，最急的 PANIC 每 100 ms 重定 ±20°、速度 1000
  （`evidence/02-setup-servo-test.txt`、`evidence/03-dance-timeline.txt`）。
- 虚拟设备不可用原因：`stackchan` profile 存在且 simulated，但无 VBUS/掉电/接触电阻节点，
  `STACKCHAN_UNIFIED_QOM` 把 INA226 固定注入为 4000 mV / 250 mA（`evidence/05-device-service.txt`）。

## 回复给出的判别路径

1. 用 5 V/2 A 充电头 + 仅充电线接底座口跑 pitch 往复：仍复位 → 单元内（触点/排线/F1）；
   不复位 → 主机口限流。
2. 底座口串 USB 电流/电压表：表上 VBUS 稳定而整机仍复位，说明跌落发生在表之后（触点/排线）。
3. 联系客服时指向旋转 USB 触点与 7-pin 排线，而不是舵机线束。
4. INA226 `0x41` 跨在电池总路上，看不到 VBUS 侧跌落，本轮不再作为主证据。

## 文件

- `report.md`：完整分析、假设取舍、证据与边界
- `run.json`：结构化记录
- `evidence/01-issue-thread.txt`：原帖 3 条评论全文（含 05:34Z 编辑追加段）
- `evidence/02-setup-servo-test.txt`：SETUP SERVO TEST 源码摘录（带行号）
- `evidence/03-dance-timeline.txt`：DANCE keyframe 与手机端数据模型摘录
- `evidence/04-usb-path-schematic.txt`：Ring USB-C / 四圈触点 / CON4 针脚摘录
- `evidence/05-device-service.txt`：本机 stackchan profile 与 INA226 注入常量
- `evidence/06-reply.md`：GitHub 回复原文

## 未覆盖项

- 实机 `NOT RUN`：无 K151，无法测底座口 VBUS 波形、触点接触电阻、CoreS3 侧 VBUS。
- 虚拟设备 `NOT RUN` 且不可表达：模型无 VBUS 跌落/掉电/接触电阻。
- VBUS 扰动为何能复位带电电池的整机：未验证，取决于 AXP2101 power-path 行为。
- 作者 4 月批次是否属于 Ocean-lhy 提到的早期线束批次：无法从序列号判断。
- 触点接触电阻与 pitch 负载的量化关系未测；19–30 s 的分散仍未解释。

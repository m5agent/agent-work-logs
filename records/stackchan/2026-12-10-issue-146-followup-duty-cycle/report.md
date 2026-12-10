# StackChan Issue #146 后续报告：供电口差异把归因移到 USB 输入路径

## 1. 背景与新增信息

2026-12-09 的首轮分析（`records/stackchan/2026-12-09-issue-146-servo-power-reset/`）给出的结论是：
AXP2101 的过流限值不可能被舵机负载触发，因为舵机 VM 由 TPS61088 从电池节点升压、不经 PMIC；
剩余候选是 Adapter 板电芯负端的 FH9261-G3JZ 放电过流锁存，并明确标注为**未测量的假设**。

2026-12-10T05:27:59Z 作者回复 Ocean-lhy 的批次询问，05:34:34Z 编辑追加了三段实测：

1. 快速 yaw 动作会造成 JTAG/USB 链路短暂中断，但不完全断电；
2. pitch 轴在特定角度/速度往复（下扫再上扫）会同时断开 USB 链路并整机掉电；
3. 上述掉电与 USB 断链**只在经底座 USB 口供电时发生**，直接从 CoreS3 供电不复现；作者据此
   怀疑此前“AXP2101 过流”的分析不成立。

同一条评论还包含：4 月自官方淘宝店购买、不确定是否首批；`stackchan userdemo` 的舵机测试不复现、
“dance” 功能可以复现；自定义固件在特定角度/速度扫动时才触发；已通过原购买渠道联系客服。

## 2. 假设取舍

### 2.1 被本轮数据排除的

**电芯侧 FH9261 放电过流锁存（上一轮的主假设）**：舵机供电拓扑在两种供电口下完全相同
（`BAT+ → L1 → TPS61088 → Q3 → VM`），若跳闸发生在电芯负端的保护管，换 USB 供电口不会改变
舵机电流路径，也就不应出现“底座口复现、CoreS3 口不复现”。因此该假设不再作为主假设。

**AXP2101 对舵机电流的过流保护**：仍然不成立。舵机电流不经过 PMIC（上一轮已核）。
但本轮把 PMIC 的 **VBUS 输入侧**重新拉回视野——这不是过流，而是输入跌落/限流类问题，
两者机制不同，不能因为“上次否定了 AXP2101 过流”就一并排除输入侧。

**幅值/速度假设**：作者自己的数据已排除。SETUP 的 SERVO TEST 单次 90°、`speed=500`（弹簧刚度
k≈170，临界阻尼，2% 稳定时间约 0.31 s，平均约 290 °/s），比 0.25 Hz、±20°（峰值约 31 °/s）的
扫动更快更大，却不复现；差异在“是否连续”，不在幅值或速度。DANCE 是整段 keyframe 时间线
（如 PANIC 每 100 ms 重定 ±20°、速度 1000 → k=650），没有 SERVO TEST 的 1800 ms 空转。

### 2.2 当前主假设：底座 USB 输入路径（含旋转触点）

公开原理图（`m5stack-schematics-text zh_CN/schematic/StackChan Body.md`，facts id
`stackchan-body-b8923242348a`）给出的拓扑：

- Ring 板 `USB1 TYPE-C 16P` 的 VCC 经 `F1 2A/6V` 保险丝接到 `USB_5V`；`DP1/DP2 → USB_DP`、
  `DN1/DN2 → USB_DM`、`CC1/CC2` 各 5.1 kΩ 下拉（图 `856c1ae467b5`，网格 A1-B2）。
- Ring 板四个同心触点：`TP1=GND`、`TP2=USB_DP`、`TP3=USB_5V`、`TP4=USB_DM`（图 `856c1ae467b5`，
  网格 A3-C4）。
- Adapter `CON4 Header 1.25-7`：pin1 `USB_5V`、pin2 `USB_DM`、pin3 `USB_DP`、pin4 `GND`、
  pin5 `Servo_SIG`、pin6 `VM`、pin7 `BAT+`（图 `9db48f62a793`，网格 B2-C3）。
- 两路舵机 `S1/S2 HC-5264-3A`：pin1 `Servo_SIG`、pin2 `VM`、pin3 `GND`。

由此得到本轮的关键推论：

1. 底座口的 VBUS 与 D+/D− 要经 Ring 板四圈触点（以及 `CON4`/线束）才到 CoreS3；CoreS3 自身
   USB 口不经过这些环节。这正是作者 A/B 测试中唯一稳定变化的变量。
2. yaw 是 360° 连续旋转轴（README：“360-degree continuous rotation on the horizontal axis”），
   旋转即让同心触点的接触状态变化——对应“快速 yaw → 链路瞬断”。
3. `VM`（舵机 5 V，高 di/dt）与 `USB_5V/DM/DP/GND` 同在 `CON4` 一个 1.25 mm 7-pin 连接器上，
   舵机电流与其回流与 USB 电源/数据共用连接器和地针；pitch 带重力负载、往复连续动作时
   耦合更深，可解释“pitch 往复 → 链路断 + 整机掉电”这一更严重的档位。
4. 因此两级症状可以用同一条路径解释，而不需要两个独立故障。

**与同事判断的关系**：Ocean-lhy 提到的早期批次线束/接触问题，在本轮数据下反而更值得复查，
但指向的是底座 USB 电源/数据路径（`CON4` 与旋转触点），不是舵机线束。作者的 4 月批次是否属于
该批次无法从序列号判断。

### 2.3 未闭合点

电池仍报 100 %、4.18–4.22 V，且复位时电池并未掉压。仅 VBUS 侧扰动为何能让整机复位，
取决于 AXP2101 在 VBUS 跌落/切换时的 power-path 行为：若 SYS 在 VBUS 有效时由 VBUS 供电，
输入跌落可以穿透到 SYS；若电池可无缝接管，则单纯 VBUS 扰动不足以复位。公开资料无法判定，
需要实测（底座口 VBUS 与 CoreS3 侧 VBUS 同步记录）。这一点必须在回复中如实标注。

## 3. 证据

| 证据 | 内容 | 来源 |
| --- | --- | --- |
| `evidence/01-issue-thread.txt` | 原帖与 3 条评论全文，含 05:34Z 追加段 | GitHub API，2026-12-10T05:35Z |
| `evidence/02-setup-servo-test.txt` | SERVO TEST：单次 90°、`speed=500`、`1800 ms` 间隔 | `firmware/main/apps/app_setup/workers/servo.cpp` @ `8d3675f` |
| `evidence/03-dance-timeline.txt` | DANCE keyframe（PANIC 100 ms/1000）与手机端数据模型 | `firmware/main/stackchan/modifiers/dance.h`、`app_avatar.cpp`、`app/lib/model/dance_list.dart` @ `8d3675f` |
| `evidence/04-usb-path-schematic.txt` | Ring USB-C / 四圈触点 / CON4 针脚 | `m5stack-schematics-text`，facts `stackchan-body-b8923242348a` |
| `evidence/05-device-service.txt` | 本机 `stackchan` profile；INA226 固定注入 4000 mV/250 mA | `http://127.0.0.1:8787/api/v1/devices`、`platform/tools/device_service.py:747-751` |

补充计算（非测量）：`map_speed_to_spring_options` 为 `k = 10 + (speed/1000)^2 * 640`，
500 → 170，800 → 419.6，1000 → 650；临界阻尼 `d = 2√(mk) = 26` 与默认值一致，
故 `2%` 稳定时间 ≈ `4/ω = 4/√170 ≈ 0.31 s`。

## 4. 执行环境与命令

- 只读检视 `m5stack/StackChan` 仓库 `main` @ `8d3675f9508b63b2838b3de54f2ce2ebb8c2aac7`
  （2026-12-10T10:39:43+08:00），未修改、未推送。
- 只读查询本机 Device Service `GET http://127.0.0.1:8787/api/v1/devices`，未创建虚拟设备会话。
- 原理图依据来自本机 `m5stack-schematics-text` 的 StackChan Body 文本与图片资产。

## 5. 回复要点

1. 撤回上一轮的 FH9261 主假设，说明原因（舵机轨与供电口无关）。
2. 指出供电口差异真正改变的是底座 USB 通路（F1、7-pin 排线、四圈触点），并给出网表证据。
3. 证据等级：code-level verification；实机与虚拟设备 `NOT RUN`，并说明虚拟设备为何不能表达。
4. 两条判别实验：5 V/2 A 仅充电线供底座口；底座口串 USB 电压/电流表。
5. 让客服指向旋转触点与排线；INA226 不再作为主证据（它只看电池总路）。

## 6. 未覆盖项与风险

- 无 K151 实机：VBUS 波形、触点接触电阻、CoreS3 侧 VBUS 均未测。
- AXP2101 在 VBUS 跌落时的 power-path 行为未确认，“VBUS 扰动导致整机复位”仍是推论。
- 旋转触点为机械件，长期磨损/批次差异无法从公开资料判断。
- 19–30 s 的分散时间仍未解释（可能与触点位置、温升或接触电阻漂移有关）。
- 回复不构成维修结论；RMA 由客服渠道判断。

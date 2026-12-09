# StackChan Issue #146 K151 连续舵机动作后整机复位（电源路径归因）

- 日期：`2026-12-09`
- 结果：`REVIEW`
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/StackChan/issues/146
- GitHub 回复：https://github.com/m5stack/StackChan/issues/146#issuecomment-7555171418
- 回复原文：`evidence/08-reply.md`（单条英文回复，未关闭 issue、未改目标仓库）
- 环境：macOS；公开原理图与官方文档只读检视；本机 Device Service profile 只做能力查询，未建会话
- 实机：无 K151，`NOT RUN`
- 虚拟设备：`NOT RUN`（模型无电池保护/升压电源路径）

## 结论

作者的问题是“连续舵机动作几秒后整机断电重启，是否是 K151 电源路径的已知限制，AXP2101 或电池保护
是否会过流跳闸”。结论分三层：

1. **AXP2101 过流不是机制**。K151 的舵机 VM(5 V) 由 TPS61088 从电池节点升压、经 Q3 高边开关输出，
   开关由 PY32 `VM_EN` 控制；AXP2101 只是同一电池节点上的并联支路（CoreS3 的 BAT 脚），舵机电流
   不经过 PMIC，其充电/输入限流不可能被舵机负载触发。
2. **剩余候选是 Adapter 板的电芯保护**（FH9261-G3JZ + 背靠背 NMOS，位于电芯负端）。该类器件的放电
   过流为锁存保护，数据手册给出的解除条件是“断开负载”，与“切断 → 舵机失电 → 重新上电重启”的现象
   吻合；3.8 s 与 19–30 s 的差异更像保护阈值随 MOSFET 温升漂移，而不是固定计时。**这只是假设，
   未经测量。**
3. **`VM_EN` 被清零不能单独证明电池/VM 轨被切断**。PY32 的 VCC 是 `BUS_3V3`，IO1 复位默认低，
   所以重启后看到 `VM_EN` 低也是正常上电初态；它证明的是 3.3 V 轨/PY32 复位。

因此本条不能给出“已知限制”的确认，也不能给出过流阈值：FH9261 系列的放电过流检测电压按型号编程
（该系列约 50–230 mV），跳闸电流由 Q1/Q2 的 Rds(on) 决定，而公开原理图两者都未给出。

## 关键证据

- 舵机供电：Power 板 `U1 TPS61088`，输入电池节点，`Q3 AH20P30Q` 高边开关输出 `VM 5V`，
  `VM_EN` 经 `R16 110K` + `Q4 S8050` 驱动 Q3（`evidence/05-power-path-excerpt.txt`、
  `evidence/02-sch-power.png`）。
- 电池电流监测：`R18 10mΩ/0805` 串在电池总路径上（电芯 → Adapter `CON4` pin7 → Power `CON4` pin7
  → `Q5 LP3218DT1G` → `BAT_IN` → `R18` → `BAT+`，TPS61088 与 BUS1 pin30 都接 `BAT+`），
  `INA226 @0x41` 跨接 `BAT+/BAT_IN`，因此该 shunt 能看到舵机电流（`evidence/04-sch-power-battery-interface.png`）。
- 电芯保护：Adapter 板 `U1 FH9261-G3JZ`，`B-` 与 `GND` 之间为 `Q1/Q2` 背靠背 NMOS，
  保护在负端（`evidence/03-sch-adapter.png`）。
- 电源轨：PY32 `U3` 的 VCC = `BUS_3V3`；Ring 板 VBUS 经 `F1 2A/6V` 保险丝
  （`evidence/05-power-path-excerpt.txt`）。
- 官方文档只给出 Y 轴 5–85° 的堵转风险提示，没有持续占空比或电流上限（`evidence/09-official-docs.txt`）。
- 本机 `stackchan` profile 存在（simulated，320×240），但 features/service_features 里没有电池保护、
  TPS61088 或 AXP2101 电源路径（`evidence/06-device-service-profile.txt`）。

## 回复给出的诊断路径

1. 以 INA226 `0x41` 的最快转换时间记录扫动全程，取切断前最后一个样本作为实测跳闸电流。
2. 改用 5 V/2 A 电源（Ring 保险丝 2 A）而不是 PC USB 口，排除主机端口限流导致的 5 V 塌陷。
3. AXP2101 VBAT 的 40 ms 采样太粗，不作为主证据。

## 文件

- `report.md`：完整分析、拓扑推导、候选机制与判别方法
- `run.json`：结构化记录
- `evidence/01-issue-context.json`：原帖正文、状态、评论（0 条）
- `evidence/02-sch-power.png` / `03-sch-adapter.png`：公开 Power / Adapter 原理图
- `evidence/04-sch-power-battery-interface.png`：电池接口与 R18/Q5/INA226 分流路径
- `evidence/05-power-path-excerpt.txt`：原理图文本中的电源网络摘录
- `evidence/06-device-service-profile.txt`：本机 StackChan 虚拟设备能力
- `evidence/07-fh9261-notes.txt`：FH9261 公开资料与“阈值不可推导”的依据
- `evidence/08-reply.md`：GitHub 回复原文
- `evidence/09-official-docs.txt`：官方文档关于角度/舵机的说明摘录

## 未覆盖项

- 实机 `NOT RUN`：无 K151，无法测量电池/VM 电流、VBUS 波形、保护跳闸点与温升。
- 虚拟设备 `NOT RUN`：模型无电池保护与升压电源路径，无法表达电源轨塌陷。
- FH9261-G3JZ 的 VDIP 档位与 Q1/Q2 型号未公开，跳闸电流无法从公开资料推导。
- 未确认 CoreS3 在 VBUS 存在时 SYS 是否仍取自电池；这决定“保护锁存能否导致整机掉电”，
  需 AXP2101 电源路径实测。
- 未验证 5 V/2 A 供电或降占空比是否消除复位。
